#pragma once
#include "SimpleSynth.h"
#include "dsp/DSP.h"
#include "events/NoteData.hpp"
#include "interface/NoteProcessor.h"
#include "synth/composed/AmpUnaryComposition.h"

namespace yzrilyzr_simplesynth {
EBCLASS(NoteDSPKeyData) {
   public:
    yzrilyzr_dsp::DSPPtr dsp = nullptr;
};
ECLASS(NoteDSP, public AmpUnaryComposition, NoteData<NoteDSPKeyData>) {
   private:
    yzrilyzr_dsp::DSPPtr dsp = nullptr;

   public:
    ~NoteDSP() = default;
    NoteDSP() : AmpUnaryComposition(nullptr) {}
    NoteDSP(NoteProcPtr a, yzrilyzr_dsp::DSPPtr dsp);
    void init(ChannelConfig & cfg) override;
    u_sample getAmp(const Note& note) const override;
    void getAmpBlock(const Note* noteSnapshots, u_sample* output, u_index length) override;
    NoteProcPtr clone() const override;
    void onRegisterParam()override;
    void visitNode(yzrilyzr_util::ClassRegister * parent, const yzrilyzr_util::NodeVisitor<yzrilyzr_util::ClassRegister*>& v) override;
    yzrilyzr_lang::String toString() const override;
    U_CLASS_INFO(NoteDSP)
    NoteDSPKeyData* init(NoteDSPKeyData * data, const Note& note) const override;
};
}  // namespace yzrilyzr_simplesynth