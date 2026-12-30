#pragma once
#include <string>

#include "events/Note.h"
#include "events/NoteData.hpp"
#include "interface/NoteProcessor.h"
#include "yzrutil.h"

namespace yzrilyzr_simplesynth {
EBCLASS(MeanFilterSrcKeyData) {
   public:
    u_sample last = 0;
};
ECLASS(MeanFilterSrc, public NoteProcessor), NoteData<MeanFilterSrcKeyData> {
   private:
    NoteProcPtr src;
    NoteProcPtr env;
    double envMulti;
    /**
     * env越大，滤波效果越强
     */
   public:
    MeanFilterSrc();
    MeanFilterSrc(NoteProcPtr src, NoteProcPtr env, double envMulti);
    u_sample getAmp(const Note& note) const override;
    bool noMoreData(const Note& note) const override;
    NoteProcPtr clone() const override;
    MeanFilterSrcKeyData* init(MeanFilterSrcKeyData * data, const Note& note) const override;
    yzrilyzr_lang::String toString() const override;
};
}  // namespace yzrilyzr_simplesynth