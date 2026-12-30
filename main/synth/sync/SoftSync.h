#pragma once
#include "SimpleSynth.h"
#include "events/NoteData.hpp"
#include "interpolator/Interpolator.h"
#include "synth/composed/AmpUnaryComposition.h"

namespace yzrilyzr_simplesynth {
// 每个Note的同步数据（扩展插值器支持）
EBCLASS(SoftSyncKeyData) {
   public:
    u_phase lastMasterPhase = 0;  // 上一帧主振荡器相位
    u_phase slavePhase = 0;       // 从振荡器相位
    u_phase syncStartPhase = 0;   // 同步起始相位（用于插值）
    float syncProgress = 0.0f;    // 同步进度[0,1]
};

// 软同步处理器
ECLASS(SoftSync, public AmpUnaryComposition, NoteData<SoftSyncKeyData>) {
   private:
    float slaveFreqRatio = 2.0f;
    u_sp<yzrilyzr_interpolator::Interpolator> syncInterp;  // 同步相位插值器
   public:
    SoftSync();
    SoftSync(NoteProcPtr slave, float ratio, u_sp<yzrilyzr_interpolator::Interpolator> interp);
    u_sample getAmp(const Note& note) const override;
    static inline u_phase lerpPhase(u_phase start, u_phase end, u_phase t) {
        return start + (end - start) * t;  // t∈[0,1]
    }
    // 设置同步插值器（如Bezier、Pow等）
    void setSyncInterpolator(u_sp<yzrilyzr_interpolator::Interpolator> interp);
    NoteProcPtr clone() const override;
    SoftSyncKeyData* init(SoftSyncKeyData * data, const Note& note) const override;
    yzrilyzr_lang::String toString() const override;
};
}  // namespace yzrilyzr_simplesynth