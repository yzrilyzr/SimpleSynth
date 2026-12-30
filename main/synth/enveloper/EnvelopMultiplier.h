#pragma once
#include "SimpleSynth.h"
#include "events/Note.h"
#include "interface/NoteProcessor.h"
#include "synth/operator/AmpMultiplier.h"

namespace yzrilyzr_simplesynth {
ECLASS(EnvelopMultiplier, public AmpMultiplier) {
   public:
    EnvelopMultiplier();
    EnvelopMultiplier(NoteProcPtr env, NoteProcPtr src);
    bool noMoreData(const Note &note) const override;
    void onRegisterParam() override;
    NoteProcPtr clone() const override;
    yzrilyzr_lang::String toString() const override;
    void postProcess(u_sample * input, u_index length) override;
    U_CLASS_INFO(EnvelopMultiplier)
};
}  // namespace yzrilyzr_simplesynth