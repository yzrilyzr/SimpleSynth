#pragma once
#include "SimpleSynth.h"
#include "events/NoteData.hpp"
#include "synth/composed/AmpUnaryComposition.h"

namespace yzrilyzr_simplesynth {
EBCLASS(HardSyncKeyData) {
   public:
    u_phase lastMasterPhase;  // 记录上一帧的主振荡器相位
    u_phase phaseSynth;
};
ECLASS(HardSync, public AmpUnaryComposition, NoteData<HardSyncKeyData>) {
   private:
    float slaveFreqRatio = 2.0f;

   public:
    HardSync();
    HardSync(NoteProcPtr slave, float slaveFreqRatio);
    u_sample getAmp(const Note& note) const override;
    NoteProcPtr clone() const override;
    HardSyncKeyData* init(HardSyncKeyData * data, const Note& note) const override;
    yzrilyzr_lang::String toString() const override;
};
}  // namespace yzrilyzr_simplesynth