#pragma once
#include "SimpleSynth.h"
#include "dsp/DSP.h"
#include "events/NoteData.hpp"
#include "synth/composed/AmpUnaryComposition.h"

namespace yzrilyzr_simplesynth {
ECLASS(PostProcessDSP, public AmpUnaryComposition) {
   private:
    yzrilyzr_dsp::DSPPtr dsp = nullptr;

   public:
    ~PostProcessDSP() = default;
    PostProcessDSP();
    PostProcessDSP(NoteProcPtr a, yzrilyzr_dsp::DSPPtr dsp);
    void init(ChannelConfig & cfg) override;
    u_sample getAmp(const Note& note) const override;
    void postProcess(u_sample * input, u_index length) override;
    NoteProcPtr clone() const override;
    void visitNode(yzrilyzr_util::ClassRegister * parent, const yzrilyzr_util::NodeVisitor<yzrilyzr_util::ClassRegister*>& v) override;
    yzrilyzr_lang::String toString() const override;
};
}  // namespace yzrilyzr_simplesynth