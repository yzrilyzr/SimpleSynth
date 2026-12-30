#include "Werckmeister.h"

#include <lang/Math.h>

using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_lang;

constexpr double Werckmeister::ratios[12];

Werckmeister::Werckmeister() { setMasterTuning(440.0); }

Werckmeister::Werckmeister(u_freq baseFreq) : baseFreq(baseFreq) { generateNoteFrequencyTable(); }

void Werckmeister::setMasterTuning(u_freq frequencyA4) {
    baseFreq = frequencyA4 / (Math::pow(2.0, 5) * ratios[9]);
    generateNoteFrequencyTable();
}

void Werckmeister::generateNoteFrequencyTable() {
    for (s_note_id id = 0; id < CHANNEL_MAX_NOTE_ID; ++id) {
        const int octave = static_cast<int>(id) / 12;
        const int degree = static_cast<int>(id) % 12;
        noteFrequencies[id] = baseFreq * Math::pow(2.0, octave) * ratios[degree];
    }
}

u_sp<NoteTuning> Werckmeister::newInstance() const { return mksp<Werckmeister>(baseFreq); }