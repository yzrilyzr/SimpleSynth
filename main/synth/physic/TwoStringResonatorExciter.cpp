#include "TwoStringResonatorExciter.h"

#include "dsp/BufferDelayer.h"
#include "dsp/IIR.h"
#include "dsp/IIRUtil.h"
#include "util/ClassRegister.h"
#include "util/Util.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_simplesynth;
void TwoStringResonatorExciter::onRegisterParam() {
    static float min = 0, max = 1;
    registerParam("NoiseMix", ParamType::Float, &noiseMixRatio, &min, &max);
    registerParam("NoiseRate", ParamType::Float, &noiseRate, &min, &max);
}
TwoStringResonatorExciter::TwoStringResonatorExciter() {}
u_sample TwoStringResonatorExciter::exciteClickFunc(u_phase mod) {
    if (mod > 1) return 0;
    mod = RingBufferUtil::mod1(mod);
    if (mod < 0.18946) return 1.0 - 3.0 * mod;
    return pow(mod - 1.0, 4.0);
}

void TwoStringResonatorExciter::init(ChannelConfig& cfg) {}
NoteProcPtr TwoStringResonatorExciter::clone() const { return mksp<TwoStringResonatorExciter>(); }
u_sample TwoStringResonatorExciter::getAmp(const Note& note) const {
    TwoStringResonatorExciterKeyData* data = getData(note);
    u_sample sumExcite = 0;
    sumExcite = exciteClickFunc(note.phaseSynth);
    u_sample_rate sampleRate = note.cfg->sampleRate;
    data->noiseRateCounter += noiseRate * sampleRate;
    static thread_local FixedRandom random;
    if (data->noiseRateCounter > sampleRate) {
        data->noiseRateCounter = 0;
        data->lastNoiseValue = random.next();
    }
    sumExcite += (u_sample)noiseMixRatio * data->lastNoiseValue;
    return sumExcite * note.velocitySynth;
}

TwoStringResonatorExciterKeyData* TwoStringResonatorExciter::init(TwoStringResonatorExciterKeyData* data, const Note& note) const {
    if (data == nullptr) {
        data = new TwoStringResonatorExciterKeyData();
    }
    data->noiseRateCounter = 0;
    data->lastNoiseValue = 0;

    return data;
}
