#pragma once

#include "interface/NoteTuning.h"

namespace yzrilyzr_simplesynth {

// Vallotti律 - Francesco Vallotti
ECLASS(Vallotti, public NoteTuning) {
   private:
    u_freq baseFreq;

    static constexpr double ratios[12] = {
        1.0,       // C
        1.059045,  // C#/Db
        1.121527,  // D
        1.188646,  // D#/Eb
        1.259330,  // E
        1.334840,  // F
        1.411405,  // F#/Gb
        1.498639,  // G
        1.585956,  // G#/Ab
        1.681175,  // A
        1.779503,  // A#/Bb
        1.886462   // B
    };

   public:
    Vallotti();
    explicit Vallotti(u_freq baseFreq);

    u_sp<NoteTuning> newInstance() const override;
    void setMasterTuning(u_freq frequencyA4) override;

   protected:
    void generateNoteFrequencyTable() override;
};

}  // namespace yzrilyzr_simplesynth