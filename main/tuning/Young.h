#pragma once

#include "interface/NoteTuning.h"

namespace yzrilyzr_simplesynth {

// Young律 - Thomas Young
ECLASS(Young, public NoteTuning) {
   private:
    u_freq baseFreq;

    // Thomas Young 律的近似比率
    static constexpr double ratios[12] = {
        1.000000,  // C
        1.055800,  // C#/Db
        1.119850,  // D
        1.187830,  // D#/Eb
        1.254040,  // E
        1.334840,  // F
        1.407920,  // F#/Gb
        1.496660,  // G
        1.583800,  // G#/Ab
        1.675000,  // A
        1.781797,  // A#/Bb
        1.881400   // B
    };

   public:
    Young();
    explicit Young(u_freq baseFreq);

    u_sp<NoteTuning> newInstance() const override;
    void setMasterTuning(u_freq frequencyA4) override;

   protected:
    void generateNoteFrequencyTable() override;
};

}  // namespace yzrilyzr_simplesynth