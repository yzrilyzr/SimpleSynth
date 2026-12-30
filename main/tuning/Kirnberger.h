#pragma once

#include "interface/NoteTuning.h"

namespace yzrilyzr_simplesynth {

// Kirnberger律 - Kirnberger III
ECLASS(Kirnberger, public NoteTuning) {
   private:
    u_freq baseFreq;

    // Kirnberger III 的12个音级比率
    static constexpr double ratios[12] = {
        1.0,       // C
        1.066667,  // C#/Db
        1.125,     // D
        1.185185,  // D#/Eb
        1.25,      // E
        1.333333,  // F
        1.422222,  // F#/Gb
        1.5,       // G
        1.6,       // G#/Ab
        1.666667,  // A
        1.777778,  // A#/Bb
        1.875      // B
    };

   public:
    Kirnberger();
    explicit Kirnberger(u_freq baseFreq);

    u_sp<NoteTuning> newInstance() const override;
    void setMasterTuning(u_freq frequencyA4) override;

   protected:
    void generateNoteFrequencyTable() override;
};

}  // namespace yzrilyzr_simplesynth