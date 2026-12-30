#pragma once
#include "events/Note.h"
#include "interface/NoteProcessor.h"

namespace yzrilyzr_simplesynth {
ECLASS(SineWave, public NoteProcessor) {
   public:
    SineWave() {}
    u_sample getAmp(const Note& note) const override;
    void getAmpBlock(const Note* note, u_sample* output, u_index length) override;
    yzrilyzr_lang::String toString() const override;
    NoteProcPtr clone() const override { return mksp<SineWave>(); }
    U_CLASS_INFO(SineWave);
};
}  // namespace yzrilyzr_simplesynth