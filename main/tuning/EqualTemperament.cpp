#include "EqualTemperament.h"

#include <lang/Math.h>

#include "SimpleSynth.h"
using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_lang;
void EqualTemperament::generateNoteFrequencyTable() {
    for (s_note_id id = 0; id < CHANNEL_MAX_NOTE_ID; id++) {
        noteFrequencies[id] = baseFreq * Math::pow(octave, static_cast<double>(id) / divider);
    }
}
EqualTemperament::EqualTemperament() : EqualTemperament(8.175798915643707333, 12, 2.0) {}
EqualTemperament::EqualTemperament(u_freq baseFreq, double divider, double octave) : baseFreq(baseFreq), divider(divider), octave(octave) { generateNoteFrequencyTable(); }
void EqualTemperament::setMasterTuning(u_freq frequencyA4) {
    baseFreq = frequencyA4 / Math::pow(octave, static_cast<double>(ID_A4) / divider);
    generateNoteFrequencyTable();
}

u_sp<NoteTuning> EqualTemperament::newInstance() const { return mksp<EqualTemperament>(baseFreq, divider, octave); }
