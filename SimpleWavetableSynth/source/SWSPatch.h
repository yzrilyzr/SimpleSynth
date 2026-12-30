//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#pragma once

#include <atomic>

#include "parameters.h"

namespace SWS {

/**
 * Shared, thread safe patch state.
 *
 * The VST controller / processor write normalized (0..1) values on the UI /
 * audio thread; the framework's NoteProcessor graph reads them while rendering.
 * All values are atomic so no data races occur while tweaking knobs.
 */
class SWSPatch {
    NO_DEFAULT_COPY(SWSPatch)
   public:
    SWSPatch();

    /** normalized 0..1 access by parameter id / by index */
    float get(ParamID id) const;
    float getI(int index) const;
    void set(ParamID id, float value);
    void setI(int index, float value);

    /** linear / exponential remap of a normalized parameter */
    float map(SWSParam id, float min, float max) const;
    float mapExp(SWSParam id, float min, float max) const;
    /** -1..1 around the knob centre */
    float bipolar(SWSParam id) const;
    /** discrete choice from an option list */
    int choice(SWSParam id, int count) const;
    int choiceIndex(int index, int count) const;

    void setPreset(int preset);
    int preset() const { return currentPreset.load(std::memory_order_relaxed); }

    void resetToDefaults();

   private:
    std::atomic<float> values[kParamCount - kParamFirst];
    std::atomic<int> currentPreset;
};

}  // namespace SWS
