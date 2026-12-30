//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#include "SWSInstrument.h"

namespace SWS {

SWSInstrument::SWSInstrument(u_sp<SWSPatch> p) : patch(std::move(p)) {}

yzrilyzr_simplesynth::NoteProcPtr SWSInstrument::get(s_bank_id bank, s_program_id program,
                                 u_sample_rate sampleRate) {
    (void)bank;
    (void)program;
    (void)sampleRate;
    return mksp<SWSVoice>(patch);
}

yzrilyzr_simplesynth::NoteProcPtr SWSInstrument::getDrumSet(s_bank_id bank,
                                                             u_sample_rate sampleRate) {
    return get(bank, 0, sampleRate);
}

}  // namespace SWS
