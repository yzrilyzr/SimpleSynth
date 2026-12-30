//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#include "controller.h"

#include <algorithm>
#include <cstring>

#include "base/source/fstreamer.h"
#include "parameters.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "vstgui/plugin-bindings/vst3editor.h"

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace yzrilyzr_SWS_vst {

namespace {
/** UTF-8 bytes -> UTF-16 (TChar). Generated C++ literals hold UTF-8 bytes. */
void toTChar(TChar* dst, const char* src, int maxLen) {
    int i = 0;
    int j = 0;
    while (src[i] != 0 && j < maxLen - 1) {
        unsigned char c = static_cast<unsigned char>(src[i]);
        if (c < 0x80) {
            dst[j++] = static_cast<TChar>(c);
            i += 1;
        } else if ((c & 0xE0) == 0xC0) {
            dst[j++] = static_cast<TChar>(((c & 0x1F) << 6) | (static_cast<unsigned char>(src[i + 1]) & 0x3F));
            i += 2;
        } else if ((c & 0xF0) == 0xE0) {
            dst[j++] = static_cast<TChar>(((c & 0x0F) << 12) | ((static_cast<unsigned char>(src[i + 1]) & 0x3F) << 6) | (static_cast<unsigned char>(src[i + 2]) & 0x3F));
            i += 3;
        } else if ((c & 0xF8) == 0xF0) {
            uint32_t cp = ((static_cast<uint32_t>(c & 0x07)) << 18) | ((static_cast<uint32_t>(src[i + 1] & 0x3F)) << 12) | ((static_cast<uint32_t>(src[i + 2] & 0x3F)) << 6) |
                          (static_cast<uint32_t>(src[i + 3] & 0x3F));
            cp -= 0x10000;
            dst[j++] = static_cast<TChar>(0xD800 + (cp >> 10));
            if (j < maxLen - 1) dst[j++] = static_cast<TChar>(0xDC00 + (cp & 0x3FF));
            i += 4;
        } else {
            i += 1;
        }
    }
    dst[j] = 0;
}

void replaceInfoTitle(Parameter* param, const char* utf8) {
    if (!param) return;
    TChar name[128];
    toTChar(name, utf8, 128);
    std::memcpy(param->getInfo().title, name, sizeof(name));
}

void replaceListStrings(StringListParameter* list, const char* const* strings, int count) {
    if (!list) return;
    TChar name[128];
    for (int i = 0; i < count; i++) {
        toTChar(name, strings[i], 128);
        list->replaceString(i, name);
    }
}
}  // namespace

/** Small editor subclass so the controller never keeps a dangling view pointer. */
class SWSVST3Editor : public VSTGUI::VST3Editor {
    NO_DEFAULT_COPY(SWSVST3Editor)
   public:
    SWSVST3Editor(SWSController* ctrl, const char* templateName) : VSTGUI::VST3Editor(ctrl, templateName, "editor.uidesc"), controller(ctrl) {}
    ~SWSVST3Editor() override {
        if (controller) controller->onEditorClosed(this);
    }

   private:
    SWSController* controller;
};

void SWSController::onEditorClosed(VSTGUI::VST3Editor* view) {
    if (editor == view) editor = nullptr;
}

tresult PLUGIN_API SWSController::initialize(FUnknown* context) {
    tresult result = EditControllerEx1::initialize(context);
    if (result != kResultOk) return result;

    lang = SWS::detectLang();
    TChar name[128];
    const SWS::ParamDef* defs = SWS::paramDefs(lang);

    // factory preset program parameter
    toTChar(name, lang == SWS::Lang::ZH ? "预设" : "Preset", 128);
    StringListParameter* programParam = new StringListParameter(name, SWS::kParamProgram, nullptr, ParameterInfo::kCanAutomate | ParameterInfo::kIsList | ParameterInfo::kIsProgramChange);
    const char* const* presets = SWS::presetNames(lang);
    for (int i = 0; i < SWS::kPresetCount; i++) {
        toTChar(name, presets[i], 128);
        programParam->appendString(name);
    }
    parameters.addParameter(programParam);

    // UI page selector (tag 999). Must be a real parameter for VSTGUI binding.
    toTChar(name, lang == SWS::Lang::ZH ? "界面页面" : "UI Page", 128);
    StringListParameter* pageParam = new StringListParameter(name, 999, nullptr, ParameterInfo::kCanAutomate);
    const char* const* pages = SWS::pageNames(lang);
    for (int i = 0; i < SWS::kPageCount; i++) {
        toTChar(name, pages[i], 128);
        pageParam->appendString(name);
    }
    parameters.addParameter(pageParam);

    // all synth parameters
    for (int i = 0; i < SWS::g_paramCount; i++) {
        const SWS::ParamDef& def = defs[i];
        toTChar(name, def.name, 128);
        int32 flags = ParameterInfo::kCanAutomate;
        if (def.itemCount > 0) {
            flags |= ParameterInfo::kIsList;
            StringListParameter* list = new StringListParameter(name, def.id, nullptr, flags);
            for (int j = 0; j < def.itemCount; j++) {
                toTChar(name, def.items[j], 128);
                list->appendString(name);
            }
            parameters.addParameter(list);
        } else {
            parameters.addParameter(new Parameter(name, def.id, nullptr, def.def, def.steps, flags));
        }
    }
    paramsRegistered = true;
    return kResultOk;
}

tresult PLUGIN_API SWSController::terminate() {
    paramsRegistered = false;
    editor = nullptr;
    return EditControllerEx1::terminate();
}

void SWSController::applyLanguage(SWS::Lang newLang) {
    if (newLang == lang) return;
    lang = newLang;

    const SWS::ParamDef* defs = SWS::paramDefs(lang);
    for (int i = 0; i < SWS::g_paramCount; i++) {
        Parameter* p = getParameterObject(SWS::kParamFirst + i);
        if (!p) continue;
        replaceInfoTitle(p, defs[i].name);
        if (defs[i].itemCount > 0) {
            replaceListStrings(dynamic_cast<StringListParameter*>(p), defs[i].items, defs[i].itemCount);
        }
    }
    replaceListStrings(dynamic_cast<StringListParameter*>(getParameterObject(SWS::kParamProgram)), SWS::presetNames(lang), SWS::kPresetCount);
    replaceListStrings(dynamic_cast<StringListParameter*>(getParameterObject(999)), SWS::pageNames(lang), SWS::kPageCount);

    if (editor) editor->exchangeView(lang == SWS::Lang::ZH ? "view_zh" : "view_en");
    auto handler = FUnknownPtr<IComponentHandler>(getComponentHandler());
    if (handler) handler->restartComponent(kParamTitlesChanged);
}

tresult PLUGIN_API SWSController::setParamNormalized(ParamID tag, ParamValue value) {
    tresult result = EditControllerEx1::setParamNormalized(tag, value);
    if (paramsRegistered && tag == SWS::kLanguage) {
        int mode = static_cast<int>(std::round(value * 2.0));
        SWS::Lang target = mode == 0 ? SWS::detectLang() : (mode == 2 ? SWS::Lang::ZH : SWS::Lang::EN);
        applyLanguage(target);
    }
    return result;
}

tresult PLUGIN_API SWSController::setComponentState(IBStream* state) {
    if (!state) return kResultFalse;
    IBStreamer streamer(state, kLittleEndian);

    int32 program = 0;
    if (!streamer.readInt32(program)) program = 0;
    setParamNormalized(SWS::kParamProgram, static_cast<ParamValue>(program) / std::max(1, SWS::kPresetCount - 1));

    for (int i = 0; i < SWS::g_paramCount; i++) {
        float value = SWS::g_paramDefs[i].def;
        streamer.readFloat(value);
        setParamNormalized(SWS::kParamFirst + i, value);
    }
    return kResultOk;
}

tresult PLUGIN_API SWSController::setState(IBStream* state) {
    if (!state) return kInvalidArgument;
    return kResultTrue;
}

tresult PLUGIN_API SWSController::getState(IBStream* state) {
    if (!state) return kInvalidArgument;
    return kResultTrue;
}

IPlugView* PLUGIN_API SWSController::createView(FIDString viewName) {
    if (FIDStringsEqual(viewName, ViewType::kEditor)) {
        auto* view = new SWSVST3Editor(this, lang == SWS::Lang::ZH ? "view_zh" : "view_en");
        editor = view;
        return view;
    }
    return nullptr;
}

tresult PLUGIN_API SWSController::getMidiControllerAssignment(int32 busIndex, int16 channel, CtrlNumber midiControllerNumber, ParamID& id) {
    (void)busIndex;
    (void)channel;
    switch (midiControllerNumber) {
        case ControllerNumbers::kCtrlVolume:
            id = SWS::kVolume;
            return kResultTrue;
        case ControllerNumbers::kCtrlPan:
            id = SWS::kPan;
            return kResultTrue;
        case ControllerNumbers::kCtrlExpression:
            id = SWS::kExpression;
            return kResultTrue;
        case ControllerNumbers::kCtrlModWheel:
            id = SWS::kModWheel;
            return kResultTrue;
        case ControllerNumbers::kCtrlSustainOnOff:
            id = SWS::kSustain;
            return kResultTrue;
        case ControllerNumbers::kPitchBend:
            id = SWS::kAftertouch;
            return kResultTrue;
        default:
            break;
    }
    return kResultFalse;
}

}  // namespace yzrilyzr_SWS_vst
