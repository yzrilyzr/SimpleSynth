#pragma once
#include "SimpleSynth.h"

namespace yzrilyzr_simplesynth {
/*
* 律制系统
* 非连续定义
*/
EBCLASS(NoteTuning) {
   protected:
    u_freq noteFrequencies[CHANNEL_MAX_NOTE_ID] = {0};
    static constexpr int ID_A4 = 69;

   public:
    /**
     * 根据音符ID的返回音符频率
     */
    inline u_freq getFrequencyByID(s_note_id id) const {
        if (id >= CHANNEL_MAX_NOTE_ID || id < 0) return noteFrequencies[CHANNEL_MAX_NOTE_ID / 2];
        return noteFrequencies[id];
    }
    /**
     * 根据A4的频率设置基频
     * e.g. A=440Hz, BaseFreq=8.175798915643707333
     */
    virtual void setMasterTuning(u_freq frequencyA4) = 0;
    virtual u_sp<NoteTuning> newInstance() const = 0;

   protected:
    // 填充调律表
    virtual void generateNoteFrequencyTable() = 0;
};
}  // namespace yzrilyzr_simplesynth
