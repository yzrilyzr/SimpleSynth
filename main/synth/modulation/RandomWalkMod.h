#pragma once
#include "SimpleSynth.h"
#include "events/NoteData.hpp"
#include "synth/modulation/NoteModulation.h"

namespace yzrilyzr_simplesynth {
EBCLASS(RandomWalkModKeyData) {
   public:
    u_index step = 0;              // 已经游走过的步数
    float value = 0;               // 当前游走值（半音）
    uint32_t state = 0x9E3779B9u;  // 每个音符独立的 xorshift 状态
};
/**
 * 随机游走：以 rate 次/秒 的频率，每次让输出在 [-range, range] 内随机走一步（最大 stepSize 半音）
 *
 * 和"每次取一个随机数"不同，它是逐步累积的，所以相邻两次的输出是连续的，
 * 适合让鸟鸣、雨声、人声之类的东西"活起来"，不会被听出周期。
 *
 * 输出乘在 note.freqSynth 上（单位：半音）。
 *
 * 注意：如果上游是 SimpleDrumAmp 这类会直接覆盖 freqSynth 的模块，
 * 本模块必须放在它的内侧（作为它的 osc），否则会被覆盖。
 */
ECLASS(RandomWalkMod, public NoteModulation, NoteData<RandomWalkModKeyData>) {
   public:
    float range = 1;          // 游走范围（半音），输出被限制在 [-range, range]
    float stepSize = 0.2f;    // 单步最大变化量（半音）
    float reversion = 0.92f;  // 每步向 0 回归的系数（<1，避免长时间贴在边界上）
    u_freq rate = 8;          // 游走速率（步/秒）
    uint32_t seed = 1;        // 随机种子

   public:
    RandomWalkMod(NoteProcPtr a, float range, float stepSize, u_freq rate, uint32_t seed);
    RandomWalkMod();
    void applyMod(Note & note) const override;
    NoteProcPtr clone() const override;
    yzrilyzr_lang::String toString() const override;
    void onRegisterParam() override;
    RandomWalkModKeyData* init(RandomWalkModKeyData * data, const Note& note) const override;
    U_CLASS_INFO(RandomWalkMod);
};
}  // namespace yzrilyzr_simplesynth
