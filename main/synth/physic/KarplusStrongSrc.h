#pragma once
#include "SynthUtil.h"
#include "array/SampleProvider.h"
#include "dsp/RingBuffer.h"
#include "events/ChannelConfig.h"
#include "events/Note.h"
#include "events/NoteData.hpp"
#include "interface/NoteProcessor.h"
#include "interface/PhaseSrc.h"
#include "interpolator/Interpolator.h"
#include "yzrutil.h"

namespace yzrilyzr_simplesynth {
EBCLASS(KarplusStrongSrcKeyData) {
   public:
    yzrilyzr_dsp::RingBufferSample buffer;
    u_normal_01 alpha = 0.5;
};
ECLASS(KarplusStrongSrc, public NoteProcessor, NoteData<KarplusStrongSrcKeyData>) {
   public:
    u_normal_01 alpha = 0.5;
    u_sp<yzrilyzr_interpolator::Interpolator> alphaInterpolator;
    u_sp<yzrilyzr_array::SampleProvider> burstSampleData;
    NoteProcPtr burst;
    u_freq constFreq = 0;
    KarplusStrongSrc();
    KarplusStrongSrc(u_normal_01 alpha, u_sp<yzrilyzr_interpolator::Interpolator> alphaInterpolator, u_sp<yzrilyzr_array::SampleProvider> burstSampleData, NoteProcPtr burst, u_freq constFreq)
        : alpha(alpha), alphaInterpolator(alphaInterpolator), burstSampleData(burstSampleData), burst(burst), constFreq(constFreq) {}
    KarplusStrongSrcKeyData* init(KarplusStrongSrcKeyData * buffer, const Note& note) const override;

   private:
    u_freq getInitSetFreq(const Note& note) const;
    u_freq getSetFreq(const Note& note) const;

   public:
    void init(ChannelConfig & cfg) override;
    NoteProcPtr clone() const override;
    u_sample getAmp(const Note& note)const override;
    yzrilyzr_lang::String toString() const override;
    void onRegisterParam() override;
    void visitNode(yzrilyzr_util::ClassRegister * parent, const yzrilyzr_util::NodeVisitor<yzrilyzr_util::ClassRegister*>& v) override;
    U_CLASS_INFO(KarplusStrongSrc);
};
EBCLASS(KarplusStrongBuilder) {
   private:
    u_sp<KarplusStrongSrc> ks;

   public:
    KarplusStrongBuilder() { ks = mksp<KarplusStrongSrc>(); }
    KarplusStrongBuilder& alpha(u_normal_01 alpha) {
        ks->alpha = alpha;
        return *this;
    }
    KarplusStrongBuilder& alpha(u_sp<yzrilyzr_interpolator::Interpolator> alpha) {
        ks->alphaInterpolator = alpha;
        return *this;
    }
    KarplusStrongBuilder& burst(NoteProcPtr burst) {
        ks->burst = burst;
        return *this;
    }
    KarplusStrongBuilder& burst(u_sp<yzrilyzr_array::SampleProvider> burst) {
        ks->burstSampleData = burst;
        return *this;
    }
    KarplusStrongBuilder& constFreq(u_freq constFreq) {
        ks->constFreq = constFreq;
        return *this;
    }
    NoteProcPtr build() { return spsc<NoteProcessor>(ks); }
};
}  // namespace yzrilyzr_simplesynth