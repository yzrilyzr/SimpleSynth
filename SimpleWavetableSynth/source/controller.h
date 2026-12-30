//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#pragma once

#include "localization.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "vstgui/plugin-bindings/vst3editor.h"

namespace yzrilyzr_SWS_vst {

class SWSController : public Steinberg::Vst::EditControllerEx1, public Steinberg::Vst::IMidiMapping {
    NO_DEFAULT_COPY(SWSController)
   public:
    SWSController() = default;
    ~SWSController() SMTG_OVERRIDE = default;

    static Steinberg::FUnknown* createInstance(void* /*context*/) { return (Steinberg::Vst::IEditController*)new SWSController(); }

    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API terminate() SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setComponentState(Steinberg::IBStream* state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setParamNormalized(Steinberg::Vst::ParamID tag, Steinberg::Vst::ParamValue value) SMTG_OVERRIDE;
    Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString name) SMTG_OVERRIDE;
    void onEditorClosed(VSTGUI::VST3Editor* view);

    Steinberg::tresult PLUGIN_API getMidiControllerAssignment(Steinberg::int32 busIndex, Steinberg::int16 channel, Steinberg::Vst::CtrlNumber midiControllerNumber,
                                                              Steinberg::Vst::ParamID& id) SMTG_OVERRIDE;

    DEFINE_INTERFACES
    DEF_INTERFACE(Steinberg::Vst::IMidiMapping)
    END_DEFINE_INTERFACES(Steinberg::Vst::EditController)
    DELEGATE_REFCOUNT(Steinberg::Vst::EditController)

   private:
    SWS::Lang lang = SWS::Lang::EN;
    VSTGUI::VST3Editor* editor = nullptr;
    bool paramsRegistered = false;

    void applyLanguage(SWS::Lang newLang);
};

}  // namespace yzrilyzr_SWS_vst
