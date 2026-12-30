#include "EnvelopMultiplier.h"

using namespace yzrilyzr_simplesynth;
EnvelopMultiplier::EnvelopMultiplier() {}
EnvelopMultiplier::EnvelopMultiplier(NoteProcPtr env, NoteProcPtr src) : AmpMultiplier(std::move(env), std::move(src)) {}
void EnvelopMultiplier::onRegisterParam() {
    AmpMultiplier::onRegisterParam();
    registerParamAlias("B", "Src");
    registerParamAlias("A", "Env");
}
bool EnvelopMultiplier::noMoreData(const Note &note) const {
    bool nmd = a->noMoreData(note);
    if (nmd) {
        b->noMoreData(note);
        const_cast<Note &>(note).requestClose(*note.cfg);
    }
    return nmd;
}
NoteProcPtr EnvelopMultiplier::clone() const { return mksp<EnvelopMultiplier>(a->clone(), b->clone()); }
yzrilyzr_lang::String EnvelopMultiplier::toString() const { return yzrilyzr_lang::StringFormat::object2string("EnvelopMultiplier", a, b); }
void EnvelopMultiplier::postProcess(u_sample *input, u_index length) { b->postProcess(input, length); }
