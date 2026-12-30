#pragma once
#include "interface/NoteProcessor.h"

namespace yzrilyzr_simplesynth {
ECLASS(SawWave, public NoteProcessor) {
   public:
    SawWave() {}
    u_sample getAmp(const Note& note) const override;
    yzrilyzr_lang::String toString() const override;
    NoteProcPtr clone() const override { return mksp<SawWave>(); }
    U_CLASS_INFO(SawWave)
};
}  // namespace yzrilyzr_simplesynth