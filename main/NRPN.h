#pragma once
#include "SimpleSynth.h"

namespace yzrilyzr_simplesynth {
EBCLASS(NRPN) {
   public:
    static constexpr uint16_t MIXER_LIMITER = 1000;
    static constexpr uint16_t MIXER_ENABLE_MIDI_CC_EFFECT = 1001;
    static constexpr uint16_t MIXER_ENABLE_MIDI_CC_ADSR = 1002;
    static constexpr uint16_t BUILDER_START = 2000;
    static constexpr uint16_t CHANNEL_3D_YAW = 1500;
    static constexpr uint16_t CHANNEL_3D_PITCH = 1501;
    static constexpr uint16_t CHANNEL_3D_DISTANCE = 1502;
    static constexpr uint16_t CHANNEL_3D_X = 1510;
    static constexpr uint16_t CHANNEL_3D_Y = 1511;
    static constexpr uint16_t CHANNEL_3D_Z = 1512;
    static constexpr uint16_t GROUP_TUNING_BY_A = 3000;  // 根据A4的频率设置组基频，映射：clamp(v/10,20,1600)
    static constexpr uint16_t GROUP_TRANSPONSE = 3001;   // 设置组转调，单位半音，映射：v - 64
    static constexpr uint16_t GROUP_LOOP_POINT = 3002;   // 设置组循环点，>0为启用该点为循环切入点
};
}  // namespace yzrilyzr_simplesynth