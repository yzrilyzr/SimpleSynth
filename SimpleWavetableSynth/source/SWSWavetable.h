//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#pragma once

#include <vector>

#include "SimpleSynth.h"
#include "array/Array.hpp"
#include "array/SampleProvider.h"
#include "parameters.h"

namespace SWS {

/**
 * A 2-D wavetable: `frames` single-cycle waveforms of `size` samples each.
 * Frame interpolation + cubic sample interpolation is handled here so the
 * oscillator only needs a phase and a table position.
 */
class Wavetable {
    NO_DEFAULT_COPY(Wavetable)
   public:
    Wavetable(yzrilyzr_lang::String name, int frames, int size);
    yzrilyzr_lang::String name;
    int frames;
    int size;

    /** raw sample from one frame (index wraps) */
    u_sample sample(int frame, u_index index) const;
    /** bipolar output for phase in [0,1) and table position in [0,1] */
    u_sample get(u_phase phase, u_phase position) const;

    std::vector<yzrilyzr_array::SampleArray> data;
};

/**
 * Factory wavetable bank. Built lazily once at first access.
 * Wavetable names match the "WT Select" parameter option list.
 */
/**
 * 2-D wavetable morph provider used by the framework's WaveSampler.
 * WaveSampler handles resampling / cubic interpolation; this class only
 * supplies the (Serum-specific) frame morph value at an integer index.
 */
class MorphWavetableProvider : public yzrilyzr_array::SampleProvider {
    NO_DEFAULT_COPY(MorphWavetableProvider)
   public:
    explicit MorphWavetableProvider(int table = 0);

    void setMorph(int table, u_phase position);
    inline u_sample operator[](u_index index) const override;
    yzrilyzr_lang::String toString() const override { return "MorphWavetableProvider"; }

   private:
    int table = 0;
    u_phase position = 0.f;
};

class WavetableBank {
    NO_DEFAULT_COPY(WavetableBank)
   public:
    static WavetableBank& instance();

    const Wavetable& get(int index) const;
    int count() const { return static_cast<int>(tables.size()); }

   private:
    WavetableBank();
    std::vector<u_sp<Wavetable>> tables;
};

}  // namespace SWS
