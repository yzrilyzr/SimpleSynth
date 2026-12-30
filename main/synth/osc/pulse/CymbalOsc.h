#pragma once
#include "SynthUtil.h"
#include "dsp/RingBuffer.h"
#include "events/NoteData.hpp"
#include "interface/NoteProcessor.h"

namespace yzrilyzr_simplesynth {
EBCLASS(CymbalOscKeyData) {
   public:
    yzrilyzr_array::Array<u_sp<yzrilyzr_dsp::RingBufferSample>> combFilters;
    yzrilyzr_array::Array<FixedRandom> randoms;
};

ECLASS(CymbalOsc, public NoteProcessor, NoteData<CymbalOscKeyData>) {
   public:
    static constexpr int MODE_WAVE = 0;
    static constexpr int MODE_RING = 1;
    static constexpr int MODE_FILTER = 2;

   private:
    NoteProcPtr mul = nullptr;
    yzrilyzr_array::IntArray osc;
    int mode;
    u_normal_01 filter_fb = 1.2;
    u_normal_01 filter_input = 0.15;

   public:
    ~CymbalOsc() = default;
    CymbalOsc();
    CymbalOsc(NoteProcPtr mul);
    CymbalOsc(NoteProcPtr mul, const yzrilyzr_array::IntArray &arr);
    CymbalOsc(NoteProcPtr mul, const yzrilyzr_array::IntArray &arr, int mode);

    void init(ChannelConfig & cfg) override;
    u_sample getAmp(const Note &note) const override;
    NoteProcPtr clone() const override;
    yzrilyzr_lang::String toString() const override;
    void onRegisterParam() override;
    void visitNode(yzrilyzr_util::ClassRegister * parent, const yzrilyzr_util::NodeVisitor<yzrilyzr_util::ClassRegister *> &v) override;
    CymbalOscKeyData *init(CymbalOscKeyData * data, const Note &note) const override;
    U_CLASS_INFO(CymbalOsc)
   private:
    u_sample square(u_freq Hz, u_time time) const;
};
}  // namespace yzrilyzr_simplesynth