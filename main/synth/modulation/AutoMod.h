#pragma once
#include "SimpleSynth.h"
#include "interface/NoteProcessor.h"
#include "synth/modulation/NoteModulation.h"

namespace yzrilyzr_simplesynth {
ECLASS(AutoMod, public NoteModulation) {
   private:
    mutable bool isMod = false;

   public:
    u_normal_01 modFreqDepth = 0;
    u_normal_01 modAmpDepth = 0;
    u_freq modRate = 0;
    u_time modDelay = 0;
    NoteProcPtr modShape = nullptr;
    ~AutoMod() = default;
    AutoMod() : NoteModulation(nullptr) {}
    AutoMod(NoteProcPtr a, u_normal_01 modFreqDepth, u_normal_01 modAmpDepth, u_freq modRate, u_time modDelay, NoteProcPtr modShape = nullptr);
    void applyMod(Note & note) const override;
    void init(ChannelConfig & cfg) override;
    bool noMoreData(const Note& note) const override;
    NoteProcPtr clone() const override;
    yzrilyzr_lang::String toString() const override;
    void onRegisterParam()override;
    void visitNode(yzrilyzr_util::ClassRegister * parent, const yzrilyzr_util::NodeVisitor<yzrilyzr_util::ClassRegister*>& v) override;
    U_CLASS_INFO(AutoMod)
};
}  // namespace yzrilyzr_simplesynth