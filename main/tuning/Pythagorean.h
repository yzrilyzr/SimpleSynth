#pragma once

#include "interface/NoteTuning.h"

namespace yzrilyzr_simplesynth {

// 毕达哥拉斯律 - 基于纯五度(3/2)的五度相生律
ECLASS(Pythagorean, public NoteTuning) {
   private:
    u_freq baseFreq;

    static constexpr double ratios[12] = {
        1.0,            // C
        256.0 / 243.0,  // C#/Db
        9.0 / 8.0,      // D
        32.0 / 27.0,    // D#/Eb
        81.0 / 64.0,    // E
        4.0 / 3.0,      // F
        729.0 / 512.0,  // F#/Gb
        3.0 / 2.0,      // G
        128.0 / 81.0,   // G#/Ab
        27.0 / 16.0,    // A
        16.0 / 9.0,     // A#/Bb
        243.0 / 128.0   // B
    };

   public:
    Pythagorean();
    explicit Pythagorean(u_freq baseFreq);

    u_sp<NoteTuning> newInstance() const override;
    void setMasterTuning(u_freq frequencyA4) override;

   protected:
    void generateNoteFrequencyTable() override;
};

}  // namespace yzrilyzr_simplesynth