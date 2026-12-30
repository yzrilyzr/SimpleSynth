#include "NoteShift.h"

#include "events/ChannelConfig.h"
#include "events/Note.h"
#include "interface/NoteTuning.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_simplesynth;
NoteShift::NoteShift(NoteProcPtr a, int shift) : AmpUnaryComposition(a) { this->shift = shift; }
NoteShift::NoteShift() : NoteShift(nullptr, 0) {
    static int32_t min = -128, max = 128;
    registerParam("Shift", ParamType::Double, &shift, &min, &max);
}
u_sample NoteShift::getAmp(const Note &note) const {
    u_phase t = note.phaseSynth;
    u_freq freq = note.cfg->tuning->getFrequencyByID(note.id + shift);
    NoteShiftKeyData *data = getData(note);
    data->freqTimeSynth += freq * note.cfg->deltaTime;
    auto &mut_note = const_cast<Note &>(note);
    mut_note.phaseSynth = data->freqTimeSynth;
    u_sample y = a->getAmp(mut_note);
    mut_note.phaseSynth = t;
    return y;
}
NoteProcPtr NoteShift::clone() const { return mksp<NoteShift>(a, shift); }
NoteShiftKeyData *NoteShift::init(NoteShiftKeyData *data, const Note &note) const {
    if (data == nullptr) data = new NoteShiftKeyData();
    data->freqTimeSynth = 0;
    return data;
}
