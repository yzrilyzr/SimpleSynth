#pragma once
#include "SimpleSynth.h"
#include "array/Array.hpp"
#include "interface/NoteProcessor.h"
#include "synth/composed/AmpUnaryComposition.h"

namespace yzrilyzr_simplesynth {
ECLASS(AmpWithCC, public AmpUnaryComposition) {
   private:
    yzrilyzr_array::IntArray cc;

   public:
    ~AmpWithCC();
    AmpWithCC();
    AmpWithCC(NoteProcPtr a, const yzrilyzr_array::IntArray& cc);
    u_sample getAmp(const Note& note) const override;
    NoteProcPtr clone() const override;
    void init(ChannelConfig & cfg) override;
    yzrilyzr_lang::String toString() const override;
};
}  // namespace yzrilyzr_simplesynth