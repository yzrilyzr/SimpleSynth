#pragma once
#include "SimpleSynth.h"
#include "array/Array.hpp"
#include "events/NoteData.hpp"
#include "synth/composed/AmpUnaryComposition.h"

namespace yzrilyzr_simplesynth {
EBCLASS(ArpeggiatorTriggerKeyData) {
   public:
    u_index lastTrigger = -1;
    yzrilyzr_array::Array<Note> notes;
    bool uniqueIDSet = false;
};
ECLASS(ArpeggiatorTrigger, public AmpUnaryComposition, NoteData<ArpeggiatorTriggerKeyData>) {
   private:
    mutable std::atomic<int> uniqueID{0};

   public:
    yzrilyzr_array::IntArray offsets;
    u_freq rate;

   public:
    ArpeggiatorTrigger(NoteProcPtr a, yzrilyzr_array::IntArray offsets, u_freq rate);
    ArpeggiatorTrigger();
    void init(ChannelConfig & cfg) override;
    u_sample getAmp(const Note& note) const override;
    NoteProcPtr clone() const override;
    yzrilyzr_lang::String toString() const override;
    bool noMoreData(const Note& note) const override;
    void onRegisterParam() override;
    ArpeggiatorTriggerKeyData* init(ArpeggiatorTriggerKeyData * data, const Note& note) const override;
    U_CLASS_INFO(ArpeggiatorTrigger);
};
}  // namespace yzrilyzr_simplesynth
