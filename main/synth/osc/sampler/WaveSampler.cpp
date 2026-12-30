#include "WaveSampler.h"

#include <cstdint>
#include <memory>
#include <string>

#include "SimpleSynth.h"
#include "array/SampleProvider.h"
#include "dsp/InterpolateFunction.h"
#include "events/Note.h"
#include "interface/NoteProcessor.h"
#include "interface/PhaseSrc.h"
#include "lang/StringFormat.hpp"
#include "yzrutil.h"

using namespace yzrilyzr_array;
using namespace yzrilyzr_util;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
void WaveSampler::onRegisterParam() {
    static u_phase phase_min = 0, phase_max = 100;
    static int32_t loop_min = 0, loop_max = 1000000;
    static u_index len_min = 0, len_max = 1000000;
    RegisterUtil::registerParamSampleData(*this, "SampleData", &sampleData);
    registerParam("PhaseMul", ParamType::Double, &phaseMul, &phase_min, &phase_max);
    registerParam("SampleOffset", ParamType::Size, &sampleOffset, &len_min, &len_max);
    registerParam("SampleLength", ParamType::Size, &sampleLength, &len_min, &len_max);
    registerParam("LoopStart", ParamType::Int, &startLoopIndex, &loop_min, &loop_max);
    registerParam("LoopEnd", ParamType::Int, &endLoopIndex, &loop_min, &loop_max);
    static const char* enumNames[] = {"LOOP_DISABLE", "LOOP_ONCE", "LOOP_LOOP", "LOOP_PING_PONG"};
    registerParamEnum("LoopType", &loopType, enumNames, 4);
}
WaveSampler::WaveSampler() {}

WaveSampler::WaveSampler(u_phase phaseMul, u_sp<SampleProvider> sampleData, u_index sampleOffset, u_index sampleLength, int32_t startLoopIndex, int32_t endLoopIndex, int loopType)
    : sampleData(sampleData), phaseMul(phaseMul), startLoopIndex(startLoopIndex), endLoopIndex(endLoopIndex), loopType(loopType), sampleOffset(sampleOffset), sampleLength(sampleLength) {
    if (endLoopIndex < startLoopIndex || endLoopIndex - startLoopIndex == 0) {
        this->loopType = LOOP_DISABLE;
    }
}
u_sample WaveSampler::getAmp(const Note& note) const {
    if (sampleData == nullptr) return 0;
    u_phase noteIndex = note.phaseSynth * phaseMul;
    u_sample d = reSampleCubicSpline(*sampleData, static_cast<double>(noteIndex) + sampleOffset);
    return d * note.velocitySynth;
}
u_sample WaveSampler::getSample(SampleProvider& sample, int32_t index) const {
    index = clampToLoop(index);
    if (index < 0 || index >= sample.length) return 0;
    return sample[index];
}
bool WaveSampler::noMoreData(const Note& note) const {
    if (sampleData == nullptr) return true;
    switch (loopType) {
        case LOOP_LOOP:
        case LOOP_PING_PONG:
            return note.closed(*note.cfg);
        case LOOP_DISABLE:
        case LOOP_ONCE:
        default:
            u_phase index = note.phaseSynth * phaseMul;
            return index >= sampleLength || note.closed(*note.cfg);
    }
}
u_sample WaveSampler::reSampleCubicSpline(SampleProvider& src, u_phase index) const {
    int32_t i = (int32_t)index;
    u_phase y0 = getSample(src, i - 1);
    u_phase y1 = getSample(src, i);
    u_phase y2 = getSample(src, i + 1);
    u_phase y3 = getSample(src, i + 2);
    return InterpolateFunction::cubicSpline(index, i, y0, y1, y2, y3);
}
int32_t WaveSampler::clampToLoop(int32_t index) const {
    switch (loopType) {
        case LOOP_LOOP: {
            if (endLoopIndex <= startLoopIndex) return index;
            if (index >= endLoopIndex) {
                int32_t loopLength = endLoopIndex - startLoopIndex;
                int32_t offset = (index - startLoopIndex) % loopLength;
                if (offset < 0) offset += loopLength;
                return startLoopIndex + offset;
            }
            return index;
        }
        case LOOP_PING_PONG: {
            if (endLoopIndex <= startLoopIndex) return index;
            if (index >= endLoopIndex) {
                int32_t loopLength = endLoopIndex - startLoopIndex;
                if (loopLength <= 1) return startLoopIndex;
                int32_t period = 2 * loopLength - 2;
                int32_t offset = (index - startLoopIndex) % period;
                if (offset < 0) offset += period;
                if (offset >= loopLength) offset = period - offset;
                return startLoopIndex + offset;
            }
            return index;
        }
        // case LOOP_DISABLE:
        // case LOOP_ONCE:
        default:
            return index;
    }
}
String WaveSampler::toString() const { return StringFormat::object2string("WaveSampler", phaseMul, sampleData, sampleOffset, sampleLength, startLoopIndex, endLoopIndex, loopType); }
NoteProcPtr WaveSampler::clone() const { return mksp<WaveSampler>(phaseMul, sampleData, sampleOffset, sampleLength, startLoopIndex, endLoopIndex, loopType); }
