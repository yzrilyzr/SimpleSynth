//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#include "cids.h"
#include "controller.h"
#include "processor.h"
#include "version.h"

#include "public.sdk/source/main/pluginfactory.h"

#ifdef U_DEBUG
#define stringPluginName "SimpleWavetableSynth_Debug"
#else
#define stringPluginName "SimpleWavetableSynth"
#endif

using namespace Steinberg::Vst;
using namespace yzrilyzr_SWS_vst;

BEGIN_FACTORY_DEF("yzrilyzr",
                  "https://www.mycompanyname.com",
                  "mailto:info@mycompanyname.com")

    DEF_CLASS2(INLINE_UID_FROM_FUID(kSWSProcessorUID),
               PClassInfo::kManyInstances,
               kVstAudioEffectClass,
               stringPluginName,
               Vst::kDistributable,
               SimpleWavetableVST3Category,
               FULL_VERSION_STR,
               kVstVersionString,
               SWSProcessor::createInstance)

    DEF_CLASS2(INLINE_UID_FROM_FUID(kSWSControllerUID),
               PClassInfo::kManyInstances,
               kVstComponentControllerClass,
               stringPluginName "Controller",
               0,
               "",
               FULL_VERSION_STR,
               kVstVersionString,
               SWSController::createInstance)

END_FACTORY
