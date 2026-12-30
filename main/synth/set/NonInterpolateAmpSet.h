#pragma once
#include "SimpleSynth.h"
#include "interface/NoteProcessor.h"
#include "util/NodeVisitor.h"

/**
 * 每个note独立NoteProcessor合成
 */

namespace yzrilyzr_simplesynth {
ECLASS(NonInterpolateAmpSet, public NoteProcessor) {
   public:
    NoteProcPtr set[CHANNEL_MAX_NOTE_ID];
    NonInterpolateAmpSet() {}
    NonInterpolateAmpSet& add(int note, NoteProcPtr noteProcessor);
    bool has(int note) const;
    u_sample getAmp(const Note& note) const override;
    void init(ChannelConfig & cfg) override;
    bool noMoreData(const Note& note) const override;
    NoteProcPtr clone() const override;
    void visitNode(yzrilyzr_util::ClassRegister * parent, const yzrilyzr_util::NodeVisitor<yzrilyzr_util::ClassRegister*>& v) override;

    U_CLASS_INFO(NonInterpolateAmpSet)
};
}  // namespace yzrilyzr_simplesynth