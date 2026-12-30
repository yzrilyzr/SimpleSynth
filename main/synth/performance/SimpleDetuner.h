#pragma once
#include <atomic>

#include "SimpleSynth.h"
#include "array/Array.hpp"
#include "events/Note.h"
#include "events/NoteData.hpp"
#include "synth/composed/AmpUnaryComposition.h"

namespace yzrilyzr_simplesynth {
EBCLASS(SimpleDetunerKeyData) {
   public:
    yzrilyzr_array::Array<Note> notes;
    bool uniqueIDSet = false;
};
ECLASS(SimpleDetuner, public AmpUnaryComposition, NoteData<SimpleDetunerKeyData>) {
   private:
    mutable std::atomic<int> uniqueID{0};

   public:
    int32_t count = 1;
    u_normal_01 offset = 0;
    u_normal_01 initPhase = 1;

    ~SimpleDetuner() = default;
    SimpleDetuner() : AmpUnaryComposition(nullptr) {}
    SimpleDetuner(NoteProcPtr a, int32_t count, u_normal_01 offset, u_normal_01 initPhase) : AmpUnaryComposition(a), count(count), offset(offset), initPhase(initPhase) {}
    u_sample getAmp(const Note& note) const override;
    NoteProcPtr clone() const override;
    yzrilyzr_lang::String toString() const override;
    void init(ChannelConfig & cfg) override;
    SimpleDetunerKeyData* init(SimpleDetunerKeyData * data, const Note& note) const override;
    void onRegisterParam() override;
    U_CLASS_INFO(SimpleDetuner);
};
}  // namespace yzrilyzr_simplesynth