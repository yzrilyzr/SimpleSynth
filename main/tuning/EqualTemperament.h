#pragma once

#include "interface/NoteTuning.h"
namespace yzrilyzr_simplesynth {
ECLASS(EqualTemperament, public NoteTuning) {
   private:
    u_freq baseFreq;
    double divider;  // 平均律分母
    double octave;

   public:
    EqualTemperament();
    EqualTemperament(u_freq baseFreq, double divider, double octave = 2.0);
    u_sp<NoteTuning> newInstance() const override;
    void setMasterTuning(u_freq frequencyA4) override;

   protected:
    void generateNoteFrequencyTable() override;
};
}  // namespace yzrilyzr_simplesynth