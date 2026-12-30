#include "FreqModAmp.h"

#include "dsp/DSP.h"
#include "lang/StringFormat.hpp"

using namespace yzrilyzr_lang;
using namespace yzrilyzr_util;
using namespace yzrilyzr_simplesynth;
FreqModAmp::FreqModAmp() : AmpBinaryComposition(nullptr, nullptr) {
    registerParamAlias("A", "Carrier");
    registerParamAlias("B", "Mod");
    static u_sample min = 0.0, max = 100.0;
    registerParam("Depth", ParamType::Gain, &depth, &min, &max);
}
FreqModAmp::FreqModAmp(NoteProcPtr dst, NoteProcPtr src, u_sample depth) : depth(depth), AmpBinaryComposition(dst, src) {}
u_sample FreqModAmp::getAmp(const Note &note) const {
    u_sample modFreq = b->getAmp(note) * depth;
    u_freq oldFreq = note.freqSynth;
    u_freq oldPhase = note.phaseSynth;
    FreqModKeyData &data = *getData(note);
    auto &mut_note = const_cast<Note &>(note);
    mut_note.freqSynth *= 1 + modFreq;
    data.phaseSynth += mut_note.freqSynth * mut_note.cfg->deltaTime;
    mut_note.phaseSynth = data.phaseSynth;
    u_sample out = a->getAmp(mut_note);
    mut_note.freqSynth = oldFreq;
    mut_note.phaseSynth = oldPhase;
    return out;
}
NoteProcPtr FreqModAmp::clone() const { return mksp<FreqModAmp>(a->clone(), b->clone(), depth); }
String FreqModAmp::toString() const { return StringFormat::object2string("FreqModAmp", a, b, depth); }
FreqModKeyData *FreqModAmp::init(FreqModKeyData *data, const Note &note) const {
    if (data == nullptr) {
        data = new FreqModKeyData();
    }
    data->phaseSynth = 0;
    return data;
}
