#pragma once
#include "SimpleSynth.h"
#include "array/Array.hpp"
#include "events/NoteData.hpp"
#include "interface/NoteProcessor.h"
#include "synth/composed/AmpUnaryComposition.h"

namespace yzrilyzr_simplesynth {
EBCLASS(MultiKeyTriggerKeyData) {
   public:
    Note** notes = nullptr;
    u_index size = 0;
    ~MultiKeyTriggerKeyData() {
        for (u_index i = 0; i < size; i++) {
            delete notes[i];
        }
        delete[] notes;
    }
};
ECLASS(MultiKeyTrigger, public AmpUnaryComposition, NoteData<MultiKeyTriggerKeyData>) {
   private:
    u_index notesCount = 0;
    yzrilyzr_array::IntArray idShift;
    yzrilyzr_array::DoubleArray velocityMul;
    mutable std::atomic<int> uniqueID{0};

   public:
    ~MultiKeyTrigger();
    MultiKeyTrigger();
    MultiKeyTrigger(NoteProcPtr a, const yzrilyzr_array::IntArray& noteShift, const yzrilyzr_array::DoubleArray& velocityMul);
    u_sample getAmp(const Note& note) const override;
    NoteProcPtr clone() const override;
    MultiKeyTriggerKeyData* init(MultiKeyTriggerKeyData * data, const Note& note) const override;
    yzrilyzr_lang::String toString() const override;
    void onRegisterParam() override;
    U_CLASS_INFO(MultiKeyTrigger);
};
}  // namespace yzrilyzr_simplesynth