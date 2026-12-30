#include "NonInterpolateAmpSet.h"

#include "collection/HashMap.hpp"
#include "events/Note.h"

using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_util;
NonInterpolateAmpSet& NonInterpolateAmpSet::add(int note, NoteProcPtr noteProcessor) {
    set[note] = noteProcessor;
    return *this;
}
bool NonInterpolateAmpSet::has(int note) const { return set[note] != nullptr; }
u_sample NonInterpolateAmpSet::getAmp(const Note& note) const {
    NoteProcPtr src = set[note.id];
    if (src == nullptr) return 0;
    return src->getAmp(note);
}
void NonInterpolateAmpSet::init(ChannelConfig& cfg) {
    for (auto& src : set) {
        if (src == nullptr) continue;
        src->init(cfg);
    }
}
bool NonInterpolateAmpSet::noMoreData(const Note& note) const {
    const NoteProcPtr& src = set[note.id];
    if (src == nullptr) return true;
    return src->noMoreData(note);
}
NoteProcPtr NonInterpolateAmpSet::clone() const {
    auto ptr = mksp<NonInterpolateAmpSet>();
    for (int32_t i = 0, setLen = CHANNEL_MAX_NOTE_ID; i < setLen; i++) {
        auto& src = set[i];
        if (src == nullptr) continue;
        ptr->set[i] = src->clone();
    }
    return ptr;
}
void NonInterpolateAmpSet::visitNode(ClassRegister* parent, const NodeVisitor<ClassRegister*>& v) {
    if (v(parent, this)) {
        for (int i = 0; i < CHANNEL_MAX_NOTE_ID; i++) {
            if (set[i] != nullptr) set[i]->visitNode(this, v);
        }
    }
}