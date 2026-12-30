#include "RandomWalkMod.h"

#include "dsp/DSP.h"
#include "events/Note.h"
#include "events/NoteUpdater.h"
#include "lang/StringFormat.hpp"

using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;

using namespace yzrilyzr_simplesynth;
RandomWalkMod::RandomWalkMod() : RandomWalkMod(nullptr, 1, 0.2f, 8, 1) {}
RandomWalkMod::RandomWalkMod(NoteProcPtr a, float range, float stepSize, u_freq rate, uint32_t seed) : NoteModulation(a), range(range), stepSize(stepSize), rate(rate), seed(seed) {
    if (this->range < 0) this->range = -this->range;
    if (this->stepSize < 0) this->stepSize = -this->stepSize;
    if (this->reversion < 0) this->reversion = 0;
}
void RandomWalkMod::applyMod(Note& note) const {
    RandomWalkModKeyData& data = *getData(note);
    if (rate > 0 && stepSize > 0) {
        // 按时间推进游走，保证与采样率无关
        u_index target = static_cast<u_index>(note.passedTime * rate);
        while (data.step < target) {
            data.step++;
            // xorshift32：每个音符一条独立的随机序列
            data.state ^= data.state << 13;
            data.state ^= data.state >> 17;
            data.state ^= data.state << 5;
            float r = static_cast<float>(data.state >> 8) * (2.0f / 16777215.0f) - 1.0f;  // [-1, 1]
            // 先向 0 回归一点，再走一步，避免游走贴在边界上不动
            float v = data.value * reversion + r * stepSize;
            if (v > range)
                v = range;
            else if (v < -range)
                v = -range;
            data.value = v;
        }
    }
    note.freqSynth *= NoteUpdater::getFreqCorrectionCoeff(data.value);
}
NoteProcPtr RandomWalkMod::clone() const {
    auto cloned = mksp<RandomWalkMod>(a->clone(), range, stepSize, rate, seed);
    cloned->reversion = reversion;
    return cloned;
}
yzrilyzr_lang::String RandomWalkMod::toString() const { return StringFormat::object2string("RandomWalkMod", a, range, stepSize, reversion, rate, seed); }
void RandomWalkMod::onRegisterParam() {
    NoteModulation::onRegisterParam();
    static float rangeMin = 0, rangeMax = 48;
    static float stepMin = 0, stepMax = 12;
    static float reversionMin = 0, reversionMax = 1;
    static u_freq rateMin = 0.01, rateMax = 100;
    registerParam("Range", ParamType::Float, &range, &rangeMin, &rangeMax);
    registerParam("StepSize", ParamType::Float, &stepSize, &stepMin, &stepMax);
    registerParam("Reversion", ParamType::Float, &reversion, &reversionMin, &reversionMax);
    registerParam("Rate", ParamType::Freq, &rate, &rateMin, &rateMax);
}
RandomWalkModKeyData* RandomWalkMod::init(RandomWalkModKeyData* data, const Note& note) const {
    if (data == nullptr) data = new RandomWalkModKeyData();
    data->step = 0;
    data->value = 0;
    // 每个音符一个不同的起点，保证同一时刻同时发声的音符不会走出同一条曲线
    data->state = seed + 0x9E3779B9u * (static_cast<uint32_t>(note.uniqueID) + 1u);
    if (data->state == 0) data->state = 0x1234567u;
    return data;
}
