#pragma once

#include "interface/NoteTuning.h"

namespace yzrilyzr_simplesynth {

// Werckmeister律 - Werckmeister III
ECLASS(Werckmeister, public NoteTuning) {
   private:
    u_freq baseFreq;

    // Werckmeister III 的近似比率
    static constexpr double ratios[12] = {
        1.000000,  // C
        1.053525,  // C#/Db
        1.117263,  // D
        1.185086,  // D#/Eb
        1.252672,  // E
        1.333333,  // F
        1.404664,  // F#/Gb
        1.494927,  // G
        1.580083,  // G#/Ab
        1.669984,  // A
        1.777778,  // A#/Bb
        1.879215   // B
    };

   public:
    Werckmeister();
    explicit Werckmeister(u_freq baseFreq);

    u_sp<NoteTuning> newInstance() const override;
    void setMasterTuning(u_freq frequencyA4) override;

   protected:
    void generateNoteFrequencyTable() override;
};

}  // namespace yzrilyzr_simplesynth