//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#pragma once

#include "Mixer.h"
#include "SWSInstrument.h"
#include "SWSPatch.h"
#include "public.sdk/source/vst/vstaudioeffect.h"

namespace yzrilyzr_SWS_vst {

class SWSProcessor : public Steinberg::Vst::AudioEffect {
    NO_DEFAULT_COPY(SWSProcessor)
   public:
    SWSProcessor();
    ~SWSProcessor() SMTG_OVERRIDE;

    static Steinberg::FUnknown* createInstance(void* /*context*/) { return (Steinberg::Vst::IAudioProcessor*)new SWSProcessor(); }

    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API terminate() SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setupProcessing(Steinberg::Vst::ProcessSetup& setup) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API canProcessSampleSize(Steinberg::int32 symbolicSampleSize) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) SMTG_OVERRIDE;

   protected:
    u_sp<yzrilyzr_simplesynth::IMixer> mixer;
    u_sp<SWS::SWSPatch> patch;
    u_sp<SWS::SWSInstrument> instrument;
    s_midichannel_id chID = 0;
    int currentProgram = 0;

    void processParameter(Steinberg::Vst::ProcessData& data);
    void processEvent(Steinberg::Vst::ProcessData& data);
    void applyProgram(int program);
    void pushAllParameters(Steinberg::Vst::ProcessData& data);
    void applyPerformanceParams();
};

}  // namespace yzrilyzr_SWS_vst
