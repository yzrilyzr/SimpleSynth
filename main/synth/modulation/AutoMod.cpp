#include "AutoMod.h"

#include "dsp/DSP.h"
#include "events/Note.h"
#include "lang/StringFormat.hpp"
#include "synth/osc/sine/SineWave.h"
#include "util/Util.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
void AutoMod::onRegisterParam() {
    NoteModulation::onRegisterParam();
    RegisterUtil::registerParamFreq(*this, "Freq", &modRate);
    RegisterUtil::registerParamNormal01(*this, "FreqDepth", &modFreqDepth);
    RegisterUtil::registerParamNormal01(*this, "AmpDepth", &modAmpDepth);
    RegisterUtil::registerParamTime(*this, "Delay", &modDelay);
    RegisterUtil::registerParamSrc(*this, "Shape", &modShape);
}
AutoMod::AutoMod(NoteProcPtr a, u_normal_01 modFreqDepth, u_normal_01 modAmpDepth, u_freq modRate, u_time modDelay, NoteProcPtr modShape)
    : NoteModulation(a), modFreqDepth(modFreqDepth), modAmpDepth(modAmpDepth), modRate(modRate), modDelay(modDelay), modShape(modShape) {}

void AutoMod::init(ChannelConfig &cfg) {
    NoteModulation::init(cfg);
    if (modShape == nullptr) {
        modShape = mksp<SineWave>();
    }
}

void AutoMod::applyMod(Note &note) const {
    u_time passedTime = note.passedTime;
    u_sample mod = 0;
    if (passedTime > modDelay || isMod) {
        static thread_local Note tmp;
        tmp.set(note);
        tmp.uniqueID = note.uniqueID;
        tmp.velocitySynth = 1;
        u_freq minRate = modRate - 1;
        u_freq maxRate = modRate + 1;
        s_note_id idMin = 0, idMax = 127;
        u_freq rate = Util::linearMap(idMin, idMax, minRate, maxRate, Util::clamp(note.id, idMin, idMax));
        rate = Util::clamp(rate, 1.0, 15.0);
        tmp.phaseSynth = (passedTime - modDelay) * rate;
        mod = modShape->getAmp(tmp);
        isMod = true;
    } else
        mod = 0;
    u_phase deltaMod = static_cast<u_phase>(mod * note.freqSynth * note.cfg->deltaTime * modFreqDepth);
    note.phaseSynth += deltaMod * 50;
    note.velocitySynth += note.velocitySynth * mod * modAmpDepth;
}

NoteProcPtr AutoMod::clone() const { return mksp<AutoMod>(a->clone(), modFreqDepth, modAmpDepth, modRate, modDelay, modShape->clone()); }
bool AutoMod::noMoreData(const Note &note) const {
    bool nmd = a->noMoreData(note);
    if (nmd) {
        u_time t = note.passedTime;
        if (t < modDelay) {
            isMod = false;
        }
    }
    return nmd;
}
String AutoMod::toString() const { return StringFormat::object2string("AutoMod", a, modFreqDepth, modAmpDepth, modRate, modDelay, modShape); }
void AutoMod::visitNode(ClassRegister *parent, const NodeVisitor<ClassRegister *> &v) {
    if (v(parent, this)) {
        if (a != nullptr) a->visitNode(this, v);
        if (modShape != nullptr) modShape->visitNode(this, v);
    }
}