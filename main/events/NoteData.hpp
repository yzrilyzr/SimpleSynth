#pragma once
#include "Note.h"
#include "SimpleSynth.h"
#include "lang/Exception.h"

namespace yzrilyzr_simplesynth {
template <typename T>
class NoteData {
    NO_DEFAULT_COPY(NoteData)
   public:
    mutable T* data[CHANNEL_MAX_VOICE] = {nullptr};
    NoteData() {}
    ~NoteData() {
        for (u_index i = 0; i < CHANNEL_MAX_VOICE; i++) {
            delete data[i];
        }
    }
    virtual T* init(T* data, const Note& note) const = 0;
    T* getData(const Note& note) const {
        if (note.uniqueID >= CHANNEL_MAX_VOICE) {
            throw yzrilyzr_lang::IndexOutOfBoundsException(yzrilyzr_lang::String("Note Unique ID >= ") + CHANNEL_MAX_VOICE);
        }
        T* t = data[note.uniqueID];
        if (t == nullptr) {
            t = init(nullptr, note);
            data[note.uniqueID] = t;
        } else if (note.dataInvalidated) {
            init(t, note);
        }
        return t;
    }
};
}  // namespace yzrilyzr_simplesynth