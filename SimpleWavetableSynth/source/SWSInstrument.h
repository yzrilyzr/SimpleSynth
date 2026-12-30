//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#pragma once

#include "SWSPatch.h"
#include "SWSVoice.h"
#include "interface/InstrumentProvider.h"

namespace SWS {

/**
 * SimpleSynth InstrumentProvider that builds a SWSVoice graph.
 * Program changes are applied to the shared patch by the VST processor, so
 * every program simply yields a voice reading the current patch state.
 */
class SWSInstrument : public yzrilyzr_simplesynth::InstrumentProvider {
    NO_DEFAULT_COPY(SWSInstrument)
   public:
    explicit SWSInstrument(u_sp<SWSPatch> patch);

    yzrilyzr_simplesynth::NoteProcPtr get(s_bank_id bank, s_program_id program, u_sample_rate sampleRate) override;
    yzrilyzr_simplesynth::NoteProcPtr getDrumSet(s_bank_id bank, u_sample_rate sampleRate) override;

   private:
    u_sp<SWSPatch> patch;
};

}  // namespace SWS
