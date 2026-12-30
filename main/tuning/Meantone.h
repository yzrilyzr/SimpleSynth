#pragma once

#include "interface/NoteTuning.h"

namespace yzrilyzr_simplesynth {

// 中庸全音律 - 四分之一逗点中庸全律
ECLASS(Meantone, public NoteTuning) {
   private:
    u_freq baseFreq;

   public:
    Meantone();
    explicit Meantone(u_freq baseFreq);

    u_sp<NoteTuning> newInstance() const override;
    void setMasterTuning(u_freq frequencyA4) override;

   protected:
    void generateNoteFrequencyTable() override;
};

}  // namespace yzrilyzr_simplesynth