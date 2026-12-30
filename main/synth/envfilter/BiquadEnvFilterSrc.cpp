#include "BiquadEnvFilterSrc.h"

#include "SimpleSynth.h"
#include "dsp/FilterPassType.h"
#include "dsp/IIR.h"
#include "dsp/IIRUtil.h"
#include "events/ChannelConfig.h"
#include "events/ChannelEvent.h"
#include "events/Note.h"
#include "interface/NoteProcessor.h"
#include "lang/Exception.h"
#include "lang/StringFormat.hpp"
#include "yzrutil.h"

using namespace yzrilyzr_dsp;
using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
void BiquadEnvFilterSrc::onRegisterParam() {
    AmpUnaryComposition::onRegisterParam();
    RegisterUtil::registerParamSrc(*this, "FreqEnv", &freqEnv);
    RegisterUtil::registerParamSrc(*this, "Q Env", &qEnv);
    RegisterUtil::registerParamSrc(*this, "Gain Env", &gainEnv);
    static const char *type_to_name[9] = {"LOWPASS", "HIGHPASS", "BANDPASS", "BANDSTOP", "NOTCH", "LOWSHELF", "HIGHSHELF", "BELL", "ALLPASS"};
    registerParamEnum("Type", (int *)&type, type_to_name, 9);
}
BiquadEnvFilterSrc::BiquadEnvFilterSrc(NoteProcPtr src, NoteProcPtr freqEnv, NoteProcPtr qEnv, FilterPassType type) : AmpUnaryComposition(src), freqEnv(freqEnv), qEnv(qEnv), type(type) {}
BiquadEnvFilterSrc::BiquadEnvFilterSrc(NoteProcPtr src, NoteProcPtr freqEnv, NoteProcPtr qEnv, NoteProcPtr gainEnv, FilterPassType type)
    : AmpUnaryComposition(src), freqEnv(freqEnv), qEnv(qEnv), gainEnv(gainEnv), type(type) {}
BiquadEnvFilterSrc::BiquadEnvFilterSrc() : BiquadEnvFilterSrc(nullptr, nullptr, nullptr, FilterPassType::LOWPASS) {}
void BiquadEnvFilterSrc::init(ChannelConfig &cfg) {
    AmpUnaryComposition::init(cfg);
    if (freqEnv == nullptr) throw NullPointerException("freqEnv == null");
    if (qEnv == nullptr) throw NullPointerException("qEnv == null");
    freqEnv->init(cfg);
    qEnv->init(cfg);
    if (gainEnv != nullptr) gainEnv->init(cfg);
}
void BiquadEnvFilterSrc::cc(ChannelConfig &cfg, ChannelControl &cc) {
    AmpUnaryComposition::cc(cfg, cc);
    freqEnv->cc(cfg, cc);
    qEnv->cc(cfg, cc);
    if (gainEnv != nullptr) gainEnv->cc(cfg, cc);
}
u_sample BiquadEnvFilterSrc::getAmp(const Note &note) const {
    u_freq freqValue = 8.175798915643707333 * Math::pow(2.0, freqEnv->getAmp(note) / 12.0);
    u_sample qValue = qEnv->getAmp(note);
    u_sample gainValue = 0;
    if (gainEnv != nullptr) gainValue = gainEnv->getAmp(note);
    u_sample y = a->getAmp(note);
    BiquadEnvFilterSrcKeyData *data = getData(note);
    IIR &iir = data->filter;
    IIRUtil::RBJ_biquad(iir, RBJParams{type, freqValue, note.cfg->sampleRate, qValue, gainValue});
    y = iir.procDsp(y);
    return y;
}
NoteProcPtr BiquadEnvFilterSrc::clone() const { return mksp<BiquadEnvFilterSrc>(a->clone(), freqEnv->clone(), qEnv->clone(), type); }
BiquadEnvFilterSrcKeyData *BiquadEnvFilterSrc::init(BiquadEnvFilterSrcKeyData *data, const Note &note) const {
    if (data == nullptr) {
        data = new BiquadEnvFilterSrcKeyData();
    }
    IIRUtil::RBJ_biquad(data->filter, RBJParams{FilterPassType::LOWPASS, 20, note.cfg->sampleRate});
    data->filter.init(note.cfg->sampleRate);
    data->filter.resetMemory();
    return data;
}
String BiquadEnvFilterSrc::toString() const { return StringFormat::object2string("BiquadEnvFilterSrc", a, freqEnv, qEnv, (int)type); }
void BiquadEnvFilterSrc::visitNode(ClassRegister *parent, const NodeVisitor<ClassRegister *> &v) {
    if (v(parent, this)) {
        if (a != nullptr) a->visitNode(this, v);
        if (freqEnv != nullptr) freqEnv->visitNode(this, v);
        if (qEnv != nullptr) qEnv->visitNode(this, v);
        if (gainEnv != nullptr) gainEnv->visitNode(this, v);
    }
}