#pragma once
#include "SynthUtil.h"
#include "events/Note.h"
#include "interface/NoteProcessor.h"

namespace yzrilyzr_simplesynth {
ECLASS(NoiseSrc, public NoteProcessor) {
   public:
    NoiseSrc() {}
    u_sample getAmp(const Note& note) const override;
    yzrilyzr_lang::String toString() const override;
    NoteProcPtr clone() const override { return mksp<NoiseSrc>(); }
    U_CLASS_INFO(NoiseSrc)
};
}  // namespace yzrilyzr_simplesynth