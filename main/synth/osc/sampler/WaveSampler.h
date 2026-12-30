#pragma once
#include "SimpleSynth.h"
#include "array/Array.hpp"
#include "array/SampleProvider.h"
#include "events/Note.h"
#include "interface/NoteProcessor.h"
#include "yzrutil.h"

namespace yzrilyzr_simplesynth {
ECLASS(WaveSampler, public NoteProcessor) {
   public:
    static constexpr int const LOOP_DISABLE = 0;
    static constexpr int const LOOP_ONCE = 1;
    static constexpr int const LOOP_LOOP = 2;
    static constexpr int const LOOP_PING_PONG = 3;

   private:
    u_sp<yzrilyzr_array::SampleProvider> sampleData;
    u_phase phaseMul = 1;
    int32_t startLoopIndex = 0;
    int32_t endLoopIndex = 0;
    int loopType = 0;
    u_index sampleOffset = 0;
    u_index sampleLength = 0;

   public:
    WaveSampler();
    WaveSampler(u_phase phaseMul, u_sp<yzrilyzr_array::SampleProvider> sampleData, u_index sampleOffset, u_index sampleLength, int32_t startLoopIndex, int32_t endLoopIndex, int loopType);
    u_sample getAmp(const Note &note) const override;
    u_sample getSample(yzrilyzr_array::SampleProvider & sample, int32_t index) const;
    bool noMoreData(const Note &note) const override;
    NoteProcPtr clone() const override;
   
   private:
    u_sample reSampleCubicSpline(yzrilyzr_array::SampleProvider & src, u_phase index) const;
    int32_t clampToLoop(int32_t index) const;
    yzrilyzr_lang::String toString() const override;
    void onRegisterParam()override;
    U_CLASS_INFO(WaveSampler)
};
EBCLASS(WaveSamplerBuilder) {
    u_phase phaseMul = 1;
    u_sp<yzrilyzr_array::SampleProvider> sampleData = nullptr;
    u_index sampleOffset = 0;
    u_index sampleLength = 0;
    int32_t startLoopIndex = 0;
    int32_t endLoopIndex = 0;
    uint8_t loopType = WaveSampler::LOOP_DISABLE;

   public:
    WaveSamplerBuilder() {}
    WaveSamplerBuilder &loop(int32_t startLoopIndex, int32_t endLoopIndex, uint8_t loopType) {
        this->startLoopIndex = startLoopIndex;
        this->endLoopIndex = endLoopIndex;
        this->loopType = loopType;
        return *this;
    }
    WaveSamplerBuilder &sampleFreq(u_phase phaseMul) {
        this->phaseMul = phaseMul;
        return *this;
    }
    /**
     * sampleDataFreq:采样数据的原始频率
     * sampleDataRate:采样数据的采样率
     */
    WaveSamplerBuilder &sampleFreq(u_freq sampleDataFreq, u_sample_rate sampleDataRate) {
        this->phaseMul = static_cast<u_phase>(sampleDataRate) / sampleDataFreq;
        return *this;
    }
    WaveSamplerBuilder &sampleOffsetLength(u_index sampleOffset, u_index sampleLength) {
        this->sampleOffset = sampleOffset;
        this->sampleLength = sampleLength;
        return *this;
    }
    WaveSamplerBuilder &sample(u_sp<yzrilyzr_array::SampleProvider> sampleData) {
        this->sampleData = sampleData;
        sampleOffsetLength(0, sampleData->length);
        return *this;
    }
    WaveSamplerBuilder &sample(const yzrilyzr_array::DoubleArray &array) {
        sample(mksp<yzrilyzr_array::DoubleArrayProvider>(array));
        return *this;
    }
    WaveSamplerBuilder &sample(const yzrilyzr_array::FloatArray &array) {
        sample(mksp<yzrilyzr_array::FloatArrayProvider>(array));
        return *this;
    }
    WaveSamplerBuilder &sample(const yzrilyzr_array::ShortArray &array) {
        sample(mksp<yzrilyzr_array::ShortArrayProvider>(array));
        return *this;
    }
    WaveSamplerBuilder &sample(const yzrilyzr_array::Array<int8_t> &array) {
        sample(mksp<yzrilyzr_array::ByteArrayProvider>(array));
        return *this;
    }
    u_sp<WaveSampler> build() { return mksp<WaveSampler>(phaseMul, sampleData, sampleOffset, sampleLength, startLoopIndex, endLoopIndex, loopType); }
};
}  // namespace yzrilyzr_simplesynth