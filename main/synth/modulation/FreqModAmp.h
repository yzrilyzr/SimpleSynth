#pragma once
#include "SimpleSynth.h"
#include "events/NoteData.hpp"
#include "interface/NoteProcessor.h"
#include "synth/composed/AmpBinaryComposition.h"

namespace yzrilyzr_simplesynth {
EBCLASS(FreqModKeyData) {
   public:
    u_phase phaseSynth = 0;
};

ECLASS(FreqModAmp, public AmpBinaryComposition, NoteData<FreqModKeyData>) {
   public:
    u_sample depth = 0;
    FreqModAmp();
    FreqModAmp(NoteProcPtr dst, NoteProcPtr src, u_sample depth);
    u_sample getAmp(const Note& note) const override;
    NoteProcPtr clone() const override;
    yzrilyzr_lang::String toString() const override;
    FreqModKeyData* init(FreqModKeyData * data, const Note& note) const override;
};
}  // namespace yzrilyzr_simplesynth