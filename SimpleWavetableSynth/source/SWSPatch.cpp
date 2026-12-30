//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#include "SWSPatch.h"

#include <algorithm>
#include <cmath>

namespace SWS {

namespace {
struct Delta {
    int preset;
    SWSParam param;
    float value;
};
#define D(pr, pa, va) {pr, pa, va}
static const Delta kDeltas[] = {
    // 1 - Basic Saw
    D(1, kOscAWT, 0.0f / 15.0f), D(1, kOscAWTPos, 0.66f), D(1, kOscALevel, 0.9f),
    D(1, kEnv1Attack, 0.02f), D(1, kEnv1Decay, 0.25f), D(1, kEnv1Sustain, 0.8f),
    // 2 - Warm Pad
    D(2, kOscAWT, 15.0f / 15.0f), D(2, kOscAWTPos, 0.35f), D(2, kOscAUnison, 0.38f),
    D(2, kOscADetune, 0.25f), D(2, kOscBOn, 1.0f), D(2, kOscBWT, 15.0f / 15.0f),
    D(2, kOscBUnison, 0.38f), D(2, kOscBDetune, 0.3f), D(2, kOscBLevel, 0.5f),
    D(2, kFilter1Cutoff, 0.42f), D(2, kFilter1Reso, 0.12f),
    D(2, kEnv1Attack, 0.35f), D(2, kEnv1Release, 0.6f),
    D(2, kFx5On, 1.0f), D(2, kFx5Mix, 0.35f), D(2, kFx7On, 1.0f), D(2, kFx7Mix, 0.4f),
    // 3 - Acid Lead
    D(3, kOscAWT, 1.0f / 15.0f), D(3, kOscAWTPos, 0.8f), D(3, kOscAWarp, 2.0f / 9.0f),
    D(3, kOscAWarpAmt, 0.72f), D(3, kFilter1Cutoff, 0.34f), D(3, kFilter1Reso, 0.58f),
    D(3, kFilter1Env1, 0.72f), D(3, kEnv1Attack, 0.015f), D(3, kEnv1Decay, 0.2f),
    D(3, kEnv1Sustain, 0.25f), D(3, kEnv1Release, 0.12f),
    D(3, kFx2On, 1.0f), D(3, kFx2Drive, 0.42f),
    // 4 - Deep Bass
    D(4, kOscAWT, 12.0f / 15.0f), D(4, kOscAWTPos, 0.3f), D(4, kOscAOctave, 0.25f),
    D(4, kOscBOn, 0.0f), D(4, kFilter1Cutoff, 0.24f), D(4, kFilter1Reso, 0.18f),
    D(4, kEnv1Attack, 0.008f), D(4, kEnv1Decay, 0.18f), D(4, kEnv1Sustain, 0.5f),
    D(4, kEnv1Release, 0.15f), D(4, kFx8On, 1.0f),
    // 5 - Glass Bell
    D(5, kOscAWT, 10.0f / 15.0f), D(5, kOscAWTPos, 0.45f), D(5, kOscBOn, 0.0f),
    D(5, kEnv1Attack, 0.0f), D(5, kEnv1Decay, 0.55f), D(5, kEnv1Sustain, 0.0f),
    D(5, kEnv1Release, 0.7f), D(5, kFilter1Cutoff, 0.8f),
    D(5, kFx7On, 1.0f), D(5, kFx7Size, 0.75f), D(5, kFx7Mix, 0.5f),
    // 6 - Plucky Dip
    D(6, kOscAWT, 11.0f / 15.0f), D(6, kOscAWTPos, 0.4f), D(6, kOscBOn, 0.0f),
    D(6, kEnv1Attack, 0.0f), D(6, kEnv1Decay, 0.14f), D(6, kEnv1Sustain, 0.0f),
    D(6, kEnv1Release, 0.2f), D(6, kFilter1Env1, 0.62f),
    D(6, kFx6On, 1.0f), D(6, kFx6Time, 0.31f), D(6, kFx6Feedback, 0.35f), D(6, kFx6Mix, 0.32f),
    // 7 - Fat Stack
    D(7, kOscAWT, 0.0f), D(7, kOscAWTPos, 0.66f), D(7, kOscAUnison, 0.6f),
    D(7, kOscADetune, 0.4f), D(7, kOscASpread, 0.7f), D(7, kOscALevel, 0.7f),
    D(7, kOscBOn, 1.0f), D(7, kOscBUnison, 0.6f), D(7, kOscBDetune, 0.4f),
    D(7, kOscBSpread, 0.7f), D(7, kOscBSemi, 0.52f), D(7, kOscBLevel, 0.6f),
    D(7, kFilter1Drive, 0.3f), D(7, kFx5On, 1.0f), D(7, kFx5Mix, 0.4f),
    // 8 - Digital Bell
    D(8, kOscAWT, 5.0f / 15.0f), D(8, kOscAWTPos, 0.5f), D(8, kOscAWarp, 4.0f / 9.0f),
    D(8, kOscAWarpAmt, 0.55f), D(8, kOscBOn, 0.0f),
    D(8, kEnv1Attack, 0.0f), D(8, kEnv1Decay, 0.6f), D(8, kEnv1Sustain, 0.0f),
    D(8, kEnv1Release, 0.5f), D(8, kFx3On, 1.0f), D(8, kFx7On, 1.0f), D(8, kFx7Mix, 0.45f),
    // 9 - Formant Vox
    D(9, kOscAWT, 3.0f / 15.0f), D(9, kOscAWTPos, 0.5f), D(9, kOscBOn, 0.0f),
    D(9, kFilter1Type, 8.0f / 12.0f), D(9, kFilter1Cutoff, 0.52f), D(9, kFilter1Reso, 0.55f),
    D(9, kEnv1Attack, 0.12f), D(9, kEnv1Release, 0.4f),
    D(9, kFx5On, 1.0f), D(9, kFx7On, 1.0f), D(9, kFx7Mix, 0.35f),
    // 10 - FM-ish Metal
    D(10, kOscAWT, 0.0f), D(10, kOscBOn, 1.0f), D(10, kOscBWT, 6.0f / 15.0f),
    D(10, kOscBWarp, 6.0f / 9.0f), D(10, kOscBWarpAmt, 0.82f), D(10, kOscBLevel, 0.65f),
    D(10, kEnv1Attack, 0.005f), D(10, kEnv1Decay, 0.4f), D(10, kEnv1Sustain, 0.1f),
    D(10, kFx3On, 1.0f), D(10, kFx3Mix, 0.4f),
    // 11 - Sweeping Pad
    D(11, kOscAWT, 7.0f / 15.0f), D(11, kOscAWTPos, 0.2f), D(11, kOscBOn, 0.0f),
    D(11, kEnv1Attack, 0.55f), D(11, kEnv1Release, 0.85f),
    D(11, kLfo1Rate, 0.12f), D(11, kLfo1Shape, 0.0f),
    D(11, kMod1Src, 10.0f / 15.0f), D(11, kMod1Amt, 0.65f), D(11, kMod1Dst, 1.0f / 23.0f),
    D(11, kFx7On, 1.0f), D(11, kFx7Size, 0.7f), D(11, kFx7Mix, 0.45f),
    // 12 - Hardstyle Lead
    D(12, kOscAWT, 13.0f / 15.0f), D(12, kOscAWTPos, 0.7f), D(12, kOscAWarp, 9.0f / 9.0f),
    D(12, kOscAWarpAmt, 0.4f), D(12, kOscBOn, 0.0f),
    D(12, kEnv1Attack, 0.01f), D(12, kEnv1Sustain, 0.9f), D(12, kEnv1Release, 0.1f),
    D(12, kFilter1Drive, 0.45f), D(12, kFx2On, 1.0f), D(12, kFx2Drive, 0.55f),
    D(12, kFx8On, 1.0f),
    // 13 - Sub Bass
    D(13, kOscAWT, 0.0f), D(13, kOscAWTPos, 0.0f), D(13, kOscAOctave, 0.25f),
    D(13, kOscBOn, 0.0f), D(13, kFilter1Cutoff, 0.18f),
    D(13, kEnv1Attack, 0.01f), D(13, kEnv1Decay, 0.2f), D(13, kEnv1Release, 0.12f),
    // 14 - Noise Sweep
    D(14, kOscAOn, 0.0f), D(14, kOscBOn, 0.0f), D(14, kNoiseOn, 1.0f),
    D(14, kNoiseType, 1.0f / 2.0f), D(14, kNoiseLevel, 0.6f),
    D(14, kFilter1Type, 4.0f / 12.0f), D(14, kFilter1Reso, 0.45f),
    D(14, kFilter1Cutoff, 0.45f), D(14, kFilter1Env1, 0.75f),
    D(14, kEnv1Attack, 0.6f), D(14, kEnv1Decay, 0.5f), D(14, kEnv1Sustain, 0.2f),
    D(14, kFx7On, 1.0f), D(14, kFx7Mix, 0.5f),
    // 15 - Detuned Choir
    D(15, kOscAWT, 4.0f / 15.0f), D(15, kOscAWTPos, 0.55f), D(15, kOscAUnison, 0.7f),
    D(15, kOscADetune, 0.28f), D(15, kOscBOn, 1.0f), D(15, kOscBWT, 4.0f / 15.0f),
    D(15, kOscBUnison, 0.7f), D(15, kOscBDetune, 0.32f), D(15, kOscBLevel, 0.55f),
    D(15, kEnv1Attack, 0.4f), D(15, kEnv1Release, 0.65f),
    D(15, kFx5On, 1.0f), D(15, kFx7On, 1.0f), D(15, kFx7Mix, 0.5f),
};
#undef D
}  // namespace

SWSPatch::SWSPatch() {
    resetToDefaults();
}

void SWSPatch::resetToDefaults() {
    for (int i = 0; i < g_paramCount; i++) {
        values[i].store(g_paramDefs[i].def, std::memory_order_relaxed);
    }
    currentPreset.store(0, std::memory_order_relaxed);
}

float SWSPatch::get(ParamID id) const {
    return getI(paramIndex(id));
}

float SWSPatch::getI(int index) const {
    if (index < 0 || index >= g_paramCount) return 0.f;
    return values[index].load(std::memory_order_relaxed);
}

void SWSPatch::set(ParamID id, float value) {
    setI(paramIndex(id), value);
}

void SWSPatch::setI(int index, float value) {
    if (index < 0 || index >= g_paramCount) return;
    values[index].store(std::max(0.f, std::min(1.f, value)), std::memory_order_relaxed);
}

float SWSPatch::map(SWSParam id, float min, float max) const {
    return min + (max - min) * get(id);
}

float SWSPatch::mapExp(SWSParam id, float min, float max) const {
    if (min <= 0.f) min = 0.0001f;
    return min * std::pow(max / min, get(id));
}

float SWSPatch::bipolar(SWSParam id) const {
    return (get(id) - 0.5f) * 2.f;
}

int SWSPatch::choice(SWSParam id, int count) const {
    return choiceIndex(static_cast<int>(id) - static_cast<int>(kParamFirst), count);
}

int SWSPatch::choiceIndex(int index, int count) const {
    int v = static_cast<int>(getI(index) * static_cast<float>(count) + 0.5f);
    return std::max(0, std::min(count - 1, v));
}

void SWSPatch::setPreset(int preset) {
    int p = std::max(0, std::min(kPresetCount - 1, preset));
    resetToDefaults();
    for (const Delta& d : kDeltas) {
        if (d.preset == p) {
            int idx = static_cast<int>(d.param) - static_cast<int>(kParamFirst);
            setI(idx, d.value);
        }
    }
    currentPreset.store(p, std::memory_order_relaxed);
}

}  // namespace SWS
