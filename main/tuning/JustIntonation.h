#pragma once

#include "interface/NoteTuning.h"

namespace yzrilyzr_simplesynth {

// 纯律 - 基于自然泛音列的简单整数比
ECLASS(JustIntonation, public NoteTuning) {
   private:
    u_freq baseFreq;

    // C大调的12个音级与主音的频率比
    static constexpr double ratios[12] = {
        1.0,          // C
        16.0 / 15.0,  // C#/Db
        9.0 / 8.0,    // D
        6.0 / 5.0,    // D#/Eb
        5.0 / 4.0,    // E
        4.0 / 3.0,    // F
        7.0 / 5.0,    // F#/Gb
        3.0 / 2.0,    // G
        8.0 / 5.0,    // G#/Ab
        5.0 / 3.0,    // A
        16.0 / 9.0,   // A#/Bb
        15.0 / 8.0    // B
    };

   public:
    JustIntonation();
    explicit JustIntonation(u_freq baseFreq);

    u_sp<NoteTuning> newInstance() const override;
    void setMasterTuning(u_freq frequencyA4) override;

   protected:
    void generateNoteFrequencyTable() override;
};

}  // namespace yzrilyzr_simplesynth