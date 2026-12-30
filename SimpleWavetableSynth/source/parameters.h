//------------------------------------------------------------------------
// GENERATED FILE - do not edit. Run tools/generate.py to regenerate.
//------------------------------------------------------------------------
#pragma once

#include <cstdint>
#include "pluginterfaces/vst/vsttypes.h"

namespace SWS {
using Steinberg::Vst::ParamID;

constexpr ParamID kParamProgram  = 900;
constexpr ParamID kParamFirst    = 1000;

enum SWSParam : ParamID {
    kVolume = kParamFirst + 0,
    kExpression = kParamFirst + 1,
    kPan = kParamFirst + 2,
    kPitchBendRange = kParamFirst + 3,
    kMasterTune = kParamFirst + 4,
    kGlide = kParamFirst + 5,
    kGlideMode = kParamFirst + 6,
    kMono = kParamFirst + 7,
    kVoiceLimit = kParamFirst + 8,
    kSustain = kParamFirst + 9,
    kLimiter = kParamFirst + 10,
    kMacro1 = kParamFirst + 11,
    kMacro2 = kParamFirst + 12,
    kMacro3 = kParamFirst + 13,
    kMacro4 = kParamFirst + 14,
    kModWheel = kParamFirst + 15,
    kAftertouch = kParamFirst + 16,
    kLanguage = kParamFirst + 17,
    kOscAOn = kParamFirst + 18,
    kOscAWT = kParamFirst + 19,
    kOscAWTPos = kParamFirst + 20,
    kOscAWarp = kParamFirst + 21,
    kOscAWarpAmt = kParamFirst + 22,
    kOscAOctave = kParamFirst + 23,
    kOscASemi = kParamFirst + 24,
    kOscAFine = kParamFirst + 25,
    kOscAUnison = kParamFirst + 26,
    kOscADetune = kParamFirst + 27,
    kOscASpread = kParamFirst + 28,
    kOscAPhase = kParamFirst + 29,
    kOscARandPhase = kParamFirst + 30,
    kOscALevel = kParamFirst + 31,
    kOscAPan = kParamFirst + 32,
    kOscBOn = kParamFirst + 33,
    kOscBWT = kParamFirst + 34,
    kOscBWTPos = kParamFirst + 35,
    kOscBWarp = kParamFirst + 36,
    kOscBWarpAmt = kParamFirst + 37,
    kOscBOctave = kParamFirst + 38,
    kOscBSemi = kParamFirst + 39,
    kOscBFine = kParamFirst + 40,
    kOscBUnison = kParamFirst + 41,
    kOscBDetune = kParamFirst + 42,
    kOscBSpread = kParamFirst + 43,
    kOscBPhase = kParamFirst + 44,
    kOscBRandPhase = kParamFirst + 45,
    kOscBLevel = kParamFirst + 46,
    kOscBPan = kParamFirst + 47,
    kOscBSync = kParamFirst + 48,
    kOscBFixPitch = kParamFirst + 49,
    kNoiseOn = kParamFirst + 50,
    kNoiseType = kParamFirst + 51,
    kNoiseLevel = kParamFirst + 52,
    kFilterRoute = kParamFirst + 53,
    kFilterMix = kParamFirst + 54,
    kFilter1On = kParamFirst + 55,
    kFilter1Type = kParamFirst + 56,
    kFilter1Cutoff = kParamFirst + 57,
    kFilter1Reso = kParamFirst + 58,
    kFilter1Drive = kParamFirst + 59,
    kFilter1Keytrack = kParamFirst + 60,
    kFilter1Env1 = kParamFirst + 61,
    kFilter1Env2 = kParamFirst + 62,
    kFilter1LFO1 = kParamFirst + 63,
    kFilter1Vel = kParamFirst + 64,
    kFilter2On = kParamFirst + 65,
    kFilter2Type = kParamFirst + 66,
    kFilter2Cutoff = kParamFirst + 67,
    kFilter2Reso = kParamFirst + 68,
    kFilter2Drive = kParamFirst + 69,
    kFilter2Keytrack = kParamFirst + 70,
    kFilter2Env1 = kParamFirst + 71,
    kFilter2Env2 = kParamFirst + 72,
    kFilter2LFO1 = kParamFirst + 73,
    kFilter2Vel = kParamFirst + 74,
    kEnv1Attack = kParamFirst + 75,
    kEnv1Hold = kParamFirst + 76,
    kEnv1Decay = kParamFirst + 77,
    kEnv1Sustain = kParamFirst + 78,
    kEnv1Release = kParamFirst + 79,
    kEnv1ACurve = kParamFirst + 80,
    kEnv1DCurve = kParamFirst + 81,
    kEnv1RCurve = kParamFirst + 82,
    kEnv1VelAttack = kParamFirst + 83,
    kEnv1VelLevel = kParamFirst + 84,
    kEnv2Attack = kParamFirst + 85,
    kEnv2Hold = kParamFirst + 86,
    kEnv2Decay = kParamFirst + 87,
    kEnv2Sustain = kParamFirst + 88,
    kEnv2Release = kParamFirst + 89,
    kEnv2ACurve = kParamFirst + 90,
    kEnv2DCurve = kParamFirst + 91,
    kEnv2RCurve = kParamFirst + 92,
    kEnv2VelAttack = kParamFirst + 93,
    kEnv2VelLevel = kParamFirst + 94,
    kLfo1Rate = kParamFirst + 95,
    kLfo1Shape = kParamFirst + 96,
    kLfo1Phase = kParamFirst + 97,
    kLfo1Smooth = kParamFirst + 98,
    kLfo1Delay = kParamFirst + 99,
    kLfo1Trigger = kParamFirst + 100,
    kLfo2Rate = kParamFirst + 101,
    kLfo2Shape = kParamFirst + 102,
    kLfo2Phase = kParamFirst + 103,
    kLfo2Smooth = kParamFirst + 104,
    kLfo2Delay = kParamFirst + 105,
    kLfo2Trigger = kParamFirst + 106,
    kMod1Src = kParamFirst + 107,
    kMod1Amt = kParamFirst + 108,
    kMod1Dst = kParamFirst + 109,
    kMod2Src = kParamFirst + 110,
    kMod2Amt = kParamFirst + 111,
    kMod2Dst = kParamFirst + 112,
    kMod3Src = kParamFirst + 113,
    kMod3Amt = kParamFirst + 114,
    kMod3Dst = kParamFirst + 115,
    kMod4Src = kParamFirst + 116,
    kMod4Amt = kParamFirst + 117,
    kMod4Dst = kParamFirst + 118,
    kMod5Src = kParamFirst + 119,
    kMod5Amt = kParamFirst + 120,
    kMod5Dst = kParamFirst + 121,
    kMod6Src = kParamFirst + 122,
    kMod6Amt = kParamFirst + 123,
    kMod6Dst = kParamFirst + 124,
    kMod7Src = kParamFirst + 125,
    kMod7Amt = kParamFirst + 126,
    kMod7Dst = kParamFirst + 127,
    kMod8Src = kParamFirst + 128,
    kMod8Amt = kParamFirst + 129,
    kMod8Dst = kParamFirst + 130,
    kMod9Src = kParamFirst + 131,
    kMod9Amt = kParamFirst + 132,
    kMod9Dst = kParamFirst + 133,
    kMod10Src = kParamFirst + 134,
    kMod10Amt = kParamFirst + 135,
    kMod10Dst = kParamFirst + 136,
    kMod11Src = kParamFirst + 137,
    kMod11Amt = kParamFirst + 138,
    kMod11Dst = kParamFirst + 139,
    kMod12Src = kParamFirst + 140,
    kMod12Amt = kParamFirst + 141,
    kMod12Dst = kParamFirst + 142,
    kMod13Src = kParamFirst + 143,
    kMod13Amt = kParamFirst + 144,
    kMod13Dst = kParamFirst + 145,
    kMod14Src = kParamFirst + 146,
    kMod14Amt = kParamFirst + 147,
    kMod14Dst = kParamFirst + 148,
    kMod15Src = kParamFirst + 149,
    kMod15Amt = kParamFirst + 150,
    kMod15Dst = kParamFirst + 151,
    kMod16Src = kParamFirst + 152,
    kMod16Amt = kParamFirst + 153,
    kMod16Dst = kParamFirst + 154,
    kFx1On = kParamFirst + 155,
    kFx1Size = kParamFirst + 156,
    kFx1Mix = kParamFirst + 157,
    kFx2On = kParamFirst + 158,
    kFx2Drive = kParamFirst + 159,
    kFx2Type = kParamFirst + 160,
    kFx2Mix = kParamFirst + 161,
    kFx3On = kParamFirst + 162,
    kFx3Rate = kParamFirst + 163,
    kFx3Depth = kParamFirst + 164,
    kFx3Feedback = kParamFirst + 165,
    kFx3Mix = kParamFirst + 166,
    kFx4On = kParamFirst + 167,
    kFx4Rate = kParamFirst + 168,
    kFx4Depth = kParamFirst + 169,
    kFx4Feedback = kParamFirst + 170,
    kFx4Stages = kParamFirst + 171,
    kFx4Mix = kParamFirst + 172,
    kFx5On = kParamFirst + 173,
    kFx5Rate = kParamFirst + 174,
    kFx5Depth = kParamFirst + 175,
    kFx5Mix = kParamFirst + 176,
    kFx6On = kParamFirst + 177,
    kFx6Time = kParamFirst + 178,
    kFx6Feedback = kParamFirst + 179,
    kFx6Mix = kParamFirst + 180,
    kFx7On = kParamFirst + 181,
    kFx7Size = kParamFirst + 182,
    kFx7Damp = kParamFirst + 183,
    kFx7Mix = kParamFirst + 184,
    kFx8On = kParamFirst + 185,
    kFx8Threshold = kParamFirst + 186,
    kFx8Ratio = kParamFirst + 187,
    kFx8Mix = kParamFirst + 188,
    kFx9On = kParamFirst + 189,
    kFx9Low = kParamFirst + 190,
    kFx9Mid = kParamFirst + 191,
    kFx9High = kParamFirst + 192,
    kFx10On = kParamFirst + 193,
    kFx10Cutoff = kParamFirst + 194,
    kFx10Reso = kParamFirst + 195,
    kFx10Mix = kParamFirst + 196,
    kParamCount = kParamFirst + 197
};

struct ParamDef {
    ParamID id;
    const char* name;
    float def;
    int steps;
    const char* const* items;
    int itemCount;
    const char* page;
};

extern const char* const kOptions_0[];
extern const char* const kOptions_1[];
extern const char* const kOptions_2[];
extern const char* const kOptions_3[];
extern const char* const kOptions_4[];
extern const char* const kOptions_5[];
extern const char* const kOptions_6[];
extern const char* const kOptions_7[];
extern const char* const kOptions_8[];
extern const char* const kOptions_9[];
extern const char* const kOptions_10[];
extern const char* const kOptions_11[];
extern const ParamDef g_paramDefs[];
extern const int g_paramCount;
extern const char* const kPresetNames[];
extern const int kPresetCount;
extern const char* const kWavetableNames[];
extern const int kWavetableCount;
extern const char* const kPageNames[];
extern const int kPageCount;
inline int paramIndex(ParamID id) { return static_cast<int>(id) - static_cast<int>(kParamFirst); }
}  // namespace SWS
