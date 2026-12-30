//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#pragma once

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/vst/vsttypes.h"

namespace yzrilyzr_SWS_vst {

#ifdef U_DEBUG
static const Steinberg::FUID kSWSProcessorUID(0x5E2A1C34, 0x7B9D4E2F, 0x8A1C3D4E, 0x5F607183);
static const Steinberg::FUID kSWSControllerUID(0x5E2A1C34, 0x7B9D4E2F, 0x8A1C3D4E, 0x5F607184);
#else
static const Steinberg::FUID kSWSProcessorUID(0x5E2A1C34, 0x7B9D4E2F, 0x8A1C3D4E, 0x5F607182);
static const Steinberg::FUID kSWSControllerUID(0x5E2A1C34, 0x7B9D4E2F, 0x8A1C3D4E, 0x5F607181);
#endif

#define SimpleWavetableVST3Category "Instrument|Synth"

}  // namespace yzrilyzr_SWS_vst
