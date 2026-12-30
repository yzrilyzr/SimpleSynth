#include "CymbalOsc.h"

#include "dsp/BiquadIIR.h"
#include "dsp/FastSin.h"
#include "dsp/FeedbackCombFilter.h"
#include "synth/util/AmplitudeSources.h"
using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_array;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_simplesynth;
void CymbalOsc::onRegisterParam() {
    static double mulMin = 0, mulMax = 10;
    static const char* type_to_name[9] = {"Wave", "RingMod", "Filter"};
    registerParam("Multiply", ParamType::NoteSrc, &mul, &mulMin, &mulMax);
    registerParamEnum("Mode", &mode, type_to_name, 3);
    registerParamIntArray("OscFreq", &osc);
    RegisterUtil::registerParamNormal01(*this, "filter_fb", &filter_fb);
    RegisterUtil::registerParamNormal01(*this, "filter_input", &filter_input);
}
CymbalOsc::CymbalOsc() : CymbalOsc(ConstAmp(1), IntArray(nullptr), MODE_WAVE) {}
CymbalOsc::CymbalOsc(NoteProcPtr mul) : CymbalOsc(mul, IntArray(nullptr), MODE_WAVE) {}
CymbalOsc::CymbalOsc(NoteProcPtr mul, const IntArray& arr) : CymbalOsc(mul, IntArray(nullptr), MODE_WAVE) {}
CymbalOsc::CymbalOsc(NoteProcPtr mul, const IntArray& arr, int mode) : mul(mul), mode(mode) {
    if (arr != nullptr) osc = Arrays::copyOf(arr, arr.length);
}
void CymbalOsc::init(ChannelConfig& cfg) {
    if (mul == nullptr) mul = ConstAmp(1);
    if (osc == nullptr) osc = IntArray{305, 444, 558, 630, 794, 824, 1136};
}
u_sample CymbalOsc::getAmp(const Note& note) const {
    u_sample sum = 0;
    u_sample mul1 = mul->getAmp(note);
    u_time time = note.passedTime;
    if (mode == MODE_RING) {
        for (int i = 0, j = osc.length; i < j; i += 2) {
            u_sample a = CymbalOsc::square(osc[i] * mul1, time);
            u_sample b = i + 1 >= j ? 1 : CymbalOsc::square(osc[i + 1] * mul1, time);
            sum += a * b;
        }
    } else if (mode == MODE_WAVE) {
        for (int i = 0, j = osc.length; i < j; i++) {
            u_freq freq = osc[i] * mul1;
            sum += CymbalOsc::square(freq, time);
        }
    } else if (mode == MODE_FILTER) {
        auto& data = *getData(note);
        u_sample_rate sampleRate = note.cfg->sampleRate;
        for (int i = 0, j = osc.length; i < j; i++) {
            RingBufferSample& cf = *(data.combFilters[i]);
            u_freq freq = osc[i] * mul1;
            u_sample delay = RingBufferUtil::freq2delayIndex(freq, sampleRate);
            cf.ensureCapacity(delay);
            u_sample coeff = RingBufferUtil::feedbackCoeff(filter_fb, freq);
            u_sample input = data.randoms[i].next();
            u_sample delayed = BufferDelayer::linearDelay(cf, delay);
            u_sample output = input * filter_input + delayed * coeff;
            cf.write(output);
            sum += output*0.5;
            sum += CymbalOsc::square(freq, time)*0.5;
        }
    }
    sum *= 2.0 / osc.length;
    return sum * note.velocitySynth;
}
u_sample CymbalOsc::square(u_freq Hz, u_time time) const {
    u_phase ft = Hz * time;
    ft = ft - (int)ft;
    u_sample sp = ft < 0.5 ? 1 : -1;
    return mode == MODE_RING ? sp : sp - fast_sin(ft * Math::TAU, Hz);
}

CymbalOscKeyData* CymbalOsc::init(CymbalOscKeyData* data, const Note& note) const {
    u_sample_rate sampleRate = note.cfg->sampleRate;
    if (data == nullptr) {
        data = new CymbalOscKeyData();
        data->combFilters = Array<u_sp<RingBufferSample>>(osc.length);
        data->randoms = Array<FixedRandom>(osc.length);
        for (int i = 0, j = osc.length; i < j; i++) {
            data->combFilters[i] = mksp<RingBufferSample>();
        }
    }
    for (int i = 0, j = osc.length; i < j; i++) {
        u_sample delay = RingBufferUtil::freq2delayIndex(osc[i], sampleRate);
        auto& cf = *data->combFilters[i];
        cf.ensureCapacity(delay);
        cf.fill(0);
    }
    return data;
}

NoteProcPtr CymbalOsc::clone() const { return mksp<CymbalOsc>(mul, osc, mode); }
String CymbalOsc::toString() const { return StringFormat::object2string("CymbalOsc", mul, osc); }
void CymbalOsc::visitNode(ClassRegister* parent, const NodeVisitor<ClassRegister*>& v) {
    if (v(parent, this)) {
        if (mul != nullptr) mul->visitNode(this, v);
    }
}