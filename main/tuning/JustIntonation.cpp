#include "JustIntonation.h"

#include <lang/Math.h>

using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_lang;

constexpr double JustIntonation::ratios[12];

JustIntonation::JustIntonation() { setMasterTuning(440.0); }

JustIntonation::JustIntonation(u_freq baseFreq) : baseFreq(baseFreq) { generateNoteFrequencyTable(); }

void JustIntonation::setMasterTuning(u_freq frequencyA4) {
    // A4 = ID 69 => octave = 5, degree = 9
    baseFreq = frequencyA4 / (Math::pow(2.0, 5) * ratios[9]);
    generateNoteFrequencyTable();
}

void JustIntonation::generateNoteFrequencyTable() {
    for (s_note_id id = 0; id < CHANNEL_MAX_NOTE_ID; ++id) {
        const int octave = static_cast<int>(id) / 12;
        const int degree = static_cast<int>(id) % 12;
        noteFrequencies[id] = baseFreq * Math::pow(2.0, octave) * ratios[degree];
    }
}

u_sp<NoteTuning> JustIntonation::newInstance() const { return mksp<JustIntonation>(baseFreq); }