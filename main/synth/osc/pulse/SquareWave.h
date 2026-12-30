#pragma once
#include "interface/NoteProcessor.h"

namespace yzrilyzr_simplesynth {
ECLASS(SquareWave, public NoteProcessor) {
   public:
    SquareWave() {}
    u_sample getAmp(const Note& note) const override;
    yzrilyzr_lang::String toString() const override;
    NoteProcPtr clone() const override { return mksp<SquareWave>(); }
    U_CLASS_INFO(SquareWave)
};
}  // namespace yzrilyzr_simplesynth