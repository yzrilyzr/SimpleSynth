#pragma once
#include "SimpleSynth.h"
#include "events/Note.h"
#include "interface/NoteProcessor.h"
#include "synth/composed/AmpUnaryComposition.h"

namespace yzrilyzr_simplesynth {
ECLASS(NoteVolBalance, public AmpUnaryComposition) {
   private:
    std::vector<u_sample> val;

   public:
    NoteVolBalance(NoteProcPtr a, std::vector<u_sample> val) : AmpUnaryComposition(a), val(val) {}
    u_sample getAmp(const Note& note) const override {
        if (val.size() != CHANNEL_MAX_NOTE_ID) return a->getAmp(note);
        return val[note.id] * a->getAmp(note);
    }
    NoteProcPtr clone() const override { return mksp<NoteVolBalance>(a, val); }
};
}  // namespace yzrilyzr_simplesynth