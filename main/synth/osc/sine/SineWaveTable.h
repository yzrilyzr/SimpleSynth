#pragma once
#include "array/Array.hpp"
#include "events/Note.h"
#include "interface/NoteProcessor.h"

namespace yzrilyzr_simplesynth {
struct SineWTArg {
    u_freq freq = 0;
    u_sample amp = 0;
    u_phase initPhase = 0;
};
ECLASS(SineWaveTable, public NoteProcessor) {
   private:
    yzrilyzr_array::Array<SineWTArg> aa;
    double baseFreq;

   public:
    ~SineWaveTable();
    SineWaveTable() = default;
    SineWaveTable(double baseFreq, const yzrilyzr_array::Array<SineWTArg>& freqAndAmp);
    u_sample getAmp(const Note& note) const override;
    NoteProcPtr clone() const override;
};
}  // namespace yzrilyzr_simplesynth