#include "MultiKeyTrigger.h"

#include "events/Note.h"
#include "events/NoteUpdater.h"
#include "lang/StringFormat.hpp"

using namespace yzrilyzr_util;
using namespace yzrilyzr_array;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
MultiKeyTrigger::~MultiKeyTrigger() {}
MultiKeyTrigger::MultiKeyTrigger() : MultiKeyTrigger(nullptr, IntArray(), DoubleArray()) {}
MultiKeyTrigger::MultiKeyTrigger(NoteProcPtr a, const IntArray& noteShift, const DoubleArray& velocityMul) : AmpUnaryComposition(a) {
    this->notesCount = noteShift.length;
    this->idShift = noteShift;
    this->velocityMul = velocityMul;
}
void MultiKeyTrigger::onRegisterParam() { AmpUnaryComposition::onRegisterParam(); }
u_sample MultiKeyTrigger::getAmp(const Note& note) const {
    u_sample sum = 0;
    MultiKeyTriggerKeyData* data = getData(note);
    Note** notes = data->notes;
    ChannelConfig& cfg = *note.cfg;
    for (u_index i = 0; i < notesCount; i++) {
        Note& n1 = *notes[i];
        NoteUpdater::preUpdateNote(n1, cfg);
        sum += a->getAmp(n1);
        NoteUpdater::postUpdateNote(n1, cfg);
    }
    return sum;
}
NoteProcPtr MultiKeyTrigger::clone() const { return mksp<MultiKeyTrigger>(a, idShift, velocityMul); }
MultiKeyTriggerKeyData* MultiKeyTrigger::init(MultiKeyTriggerKeyData* data, const Note& note) const {
    if (data == nullptr) {
        data = new MultiKeyTriggerKeyData();
        data->notes = new Note*[notesCount];
        data->size = notesCount;
        for (u_index i = 0; i < notesCount; i++) {
            int id = uniqueID.fetch_add(1);
            data->notes[i] = new Note(id);
        }
    }
    for (u_index i = 0; i < notesCount; i++) {
        Note* n = data->notes[i];
        n->set(note);
        n->id = note.id + idShift[i];
        n->velocity = note.velocity * velocityMul[i];
    }
    return data;
}
String MultiKeyTrigger::toString() const { return StringFormat::object2string("MultiKeyTrigger", a, idShift, velocityMul); }
