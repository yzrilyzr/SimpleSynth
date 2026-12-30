#pragma once
#include "SimpleSynth.h"
#include "interface/NoteProcessor.h"
#include "synth/modulation/NoteModulation.h"

namespace yzrilyzr_simplesynth {
/**
 * 力度映射曲线
 */
ECLASS(KeyVelocityMapping, public NoteModulation) {
   public:
    u_sp<yzrilyzr_interpolator::Interpolator> curve = nullptr;

    KeyVelocityMapping();
    KeyVelocityMapping(NoteProcPtr a, u_sp<yzrilyzr_interpolator::Interpolator> curve);
    void applyMod(Note & note) const override;
    void onRegisterParam() override;
    yzrilyzr_lang::String toString() const override;
};
}  // namespace yzrilyzr_simplesynth