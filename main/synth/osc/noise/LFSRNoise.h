#pragma once
#include "events/Note.h"
#include "events/NoteData.hpp"
#include "interface/NoteProcessor.h"

namespace yzrilyzr_simplesynth {
EBCLASS(LFSRNoiseData) {
   public:
    int32_t lfsrCurrent = 0;
    int32_t lfsr = 0;
    bool lfsrUpdate = false;
    int32_t nextBit(int32_t shiftCount);
};
ECLASS(LFSRNoise, public NoteProcessor, NoteData<LFSRNoiseData>) {
   private:
    int32_t shiftCount = 0;

   public:
    LFSRNoise();
    LFSRNoise(int32_t shiftCount);
    u_sample getAmp(const Note& note) const override;
    void cc(ChannelConfig & cfg, ChannelControl & cc) override;
    NoteProcPtr clone() const override;
    yzrilyzr_lang::String toString() const override;
    LFSRNoiseData* init(LFSRNoiseData * data, const Note& note) const override;
    void onRegisterParam() override;
    U_CLASS_INFO(LFSRNoise)
};
}  // namespace yzrilyzr_simplesynth