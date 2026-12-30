//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#pragma once

#include "pluginterfaces/base/fplatform.h"

#ifdef U_DEBUG
#define stringOriginalFilename "SimpleWavetableSynth_Debug.vst3"
#define stringFileDescription "SimpleWavetableSynth VST3 (Debug)"
#define FULL_VERSION_STR "0.1.0.0"
#else
#define stringOriginalFilename "SimpleWavetableSynth.vst3"
#if SMTG_PLATFORM_64
#define stringFileDescription "SimpleWavetableSynth VST3 (64Bit)"
#else
#define stringFileDescription "SimpleWavetableSynth VST3"
#endif
#define FULL_VERSION_STR "1.0.0.0"
#endif

#define stringCompanyName "yzrilyzr"
#define stringLegalCopyright "Copyright(c) 2026 yzrilyzr."
#define stringLegalTrademarks "VST is a trademark of Steinberg Media Technologies GmbH"

#define MAJOR_VERSION_INT 1
#define SUB_VERSION_INT 0
#define RELEASE_NUMBER_INT 0
#define BUILD_NUMBER_INT 0
