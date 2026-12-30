#include "Young.h"

#include <lang/Math.h>

using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_lang;

constexpr double Young::ratios[12];

Young::Young() { setMasterTuning(440.0); }

Young::Young(u_freq baseFreq) : baseFreq(baseFreq) { generateNoteFrequencyTable(); }

void Young::setMasterTuning(u_freq frequencyA4) {
    baseFreq = frequencyA4 / (Math::pow(2.0, 5) * ratios[9]);
    generateNoteFrequencyTable();
}

void Young::generateNoteFrequencyTable() {
    for (s_note_id id = 0; id < CHANNEL_MAX_NOTE_ID; ++id) {
        const int octave = static_cast<int>(id) / 12;
        const int degree = static_cast<int>(id) % 12;
        noteFrequencies[id] = baseFreq * Math::pow(2.0, octave) * ratios[degree];
    }
}

u_sp<NoteTuning> Young::newInstance() const { return mksp<Young>(baseFreq); }