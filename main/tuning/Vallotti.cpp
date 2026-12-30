#include "Vallotti.h"

#include <lang/Math.h>

using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_lang;

constexpr double Vallotti::ratios[12];

Vallotti::Vallotti() { setMasterTuning(440.0); }

Vallotti::Vallotti(u_freq baseFreq) : baseFreq(baseFreq) { generateNoteFrequencyTable(); }

void Vallotti::setMasterTuning(u_freq frequencyA4) {
    baseFreq = frequencyA4 / (Math::pow(2.0, 5) * ratios[9]);
    generateNoteFrequencyTable();
}

void Vallotti::generateNoteFrequencyTable() {
    for (s_note_id id = 0; id < CHANNEL_MAX_NOTE_ID; ++id) {
        const int octave = static_cast<int>(id) / 12;
        const int degree = static_cast<int>(id) % 12;
        noteFrequencies[id] = baseFreq * Math::pow(2.0, octave) * ratios[degree];
    }
}

u_sp<NoteTuning> Vallotti::newInstance() const { return mksp<Vallotti>(baseFreq); }