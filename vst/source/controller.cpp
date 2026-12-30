//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#include "controller.h"

#include "base/source/fstreamer.h"
#include "cids.h"
#include "io/ByteArrayOutputStream.h"
#include "io/File.h"
#include "lang/String.h"
#include "pluginterfaces/base/futils.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "util/Locale.h"
#include "util/MIDIFile.h"
#include "vstgui/lib/platform/iplatformresourceinputstream.h"
#include "vstgui/plugin-bindings/vst3editor.h"
#include "vstgui/uidescription/cstream.h"
#include "vstgui/uidescription/uicontentprovider.h"

using namespace VSTGUI;
using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace yzrilyzr_io;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_util;
using namespace yzrilyzr_array;

namespace yzrilyzr_simplesynth_vst {
//------------------------------------------------------------------------
// SimpleSynthController Implementation
//------------------------------------------------------------------------
yzrilyzr_lang::String readStreamToString(CResourceInputStream& stream) {
    ByteArrayOutputStream content;
    NEW_STACK_ARRAY(buffer, uint8_t, 4096);
    uint32_t bytesRead = 0;
    do {
        bytesRead = stream.readRaw(buffer._array, buffer.length - 1);
        if (bytesRead > 0) {
            content.write(buffer, 0, bytesRead);
        }
    } while (bytesRead == buffer.length - 1);
    return content.toString(UTF8);
}
void setString128(String128 a, yzrilyzr_util::Lang& LANG, const yzrilyzr_lang::String& key) {
    auto c16 = LANG.getc16(key);
    memcpy(a, c16, 128 * sizeof(TChar));
}
void SimpleSynthController::initProgramsAndUnits() {
    // 程序列表信息
    programListInfoGM.id = 1378;
    setString128(programListInfoGM.name, LANG, "program_list_info.inst.name");
    programListInfoGM.programCount = 129;

    // 根单元信息
    rootUnitInfo.id = kRootUnitId;
    rootUnitInfo.parentUnitId = kNoParentUnitId;
    setString128(rootUnitInfo.name, LANG, "unit_info.root.name");
    rootUnitInfo.programListId = -1;

    gmUnitInfo.id = 1838;
    gmUnitInfo.parentUnitId = kRootUnitId;
    setString128(gmUnitInfo.name, LANG, "unit_info.gm.name");
    gmUnitInfo.programListId = programListInfoGM.id;

    currentSelectedUnit = kRootUnitId;
}

tresult PLUGIN_API SimpleSynthController::initialize(FUnknown* context) {
    // Here the Plug-in will be instantiated

    //---do not forget to call parent ------
    tresult result = EditControllerEx1::initialize(context);
    if (result != kResultOk) {
        return result;
    }
    CResourceInputStream resInputStream;
    if (resInputStream.open("lang.properties")) {
        LANG.add(mksp<Properties>(readStreamToString(resInputStream)));
    }
    editorDelegate = std::make_unique<SimpleSynthEditorDelegate>(this, LANG);
    // Here you could register some parameters
    parameters.addParameter(LANG.getc16("param.channel_sustain"), nullptr, 1, 0, ParameterInfo::kCanAutomate, kParamSustain);
    parameters.addParameter(LANG.getc16("param.expression"), nullptr, 0, 1, ParameterInfo::kCanAutomate, kParamExpression);
    parameters.addParameter(LANG.getc16("param.volume"), nullptr, 0, 0.707, ParameterInfo::kCanAutomate, kParamVolume);
    parameters.addParameter(LANG.getc16("param.limiter"), nullptr, 1, 0, ParameterInfo::kCanAutomate, kParamLimiter);
    parameters.addParameter(LANG.getc16("param.pan"), nullptr, 0, 0.5, ParameterInfo::kCanAutomate, kParamPan);
    parameters.addParameter(LANG.getc16("param.chorus"), nullptr, 0, 0, ParameterInfo::kCanAutomate, kParamChorus);
    parameters.addParameter(LANG.getc16("param.reverb"), nullptr, 0, 0, ParameterInfo::kCanAutomate, kParamReverb);
    parameters.addParameter(LANG.getc16("param.portamento"), nullptr, 0, 0, ParameterInfo::kCanAutomate, kParamPortamento);
    parameters.addParameter(LANG.getc16("param.mod"), nullptr, 0, 0, ParameterInfo::kCanAutomate, kParamMod);
    parameters.addParameter(LANG.getc16("param.pitchbend"), nullptr, 0, 0.5, ParameterInfo::kCanAutomate, kParamPitchBend);
    parameters.addParameter(LANG.getc16("param.soft_pedal"), nullptr, 0, 0, ParameterInfo::kCanAutomate, kParamSoftPedal);
    parameters.addParameter(LANG.getc16("param.load_time"), nullptr, 0, 0, 0, kParamLoadTime);
    parameters.addParameter(LANG.getc16("param.sostenuto"), nullptr, 1, 0, ParameterInfo::kCanAutomate, kParamSostenuto);
    parameters.addParameter(LANG.getc16("param.phaser"), nullptr, 0, 0, ParameterInfo::kCanAutomate, kParamPhaser);

    StringListParameter* programParam =
        new StringListParameter(LANG.getc16("param.midi_program"), kParamProgram, nullptr, ParameterInfo::kCanAutomate | ParameterInfo::kIsList | ParameterInfo::kIsProgramChange);
    for (int32_t i = 0; i < 128; ++i) {
        const TChar* displayName = LANG.getc16(yzrilyzr_lang::String("midi.program.") + i);
        programParam->appendString(displayName);
    }
    const TChar* displayName = LANG.getc16("midi.drumset");
    programParam->appendString(displayName);
    parameters.addParameter(programParam);
    initProgramsAndUnits();
    return result;
}

//------------------------------------------------------------------------
tresult PLUGIN_API SimpleSynthController::terminate() {
    // Here the Plug-in will be de-instantiated, last possibility to remove some memory!

    //---do not forget to call parent ------
    return EditControllerEx1::terminate();
}

//------------------------------------------------------------------------
tresult PLUGIN_API SimpleSynthController::setComponentState(IBStream* state) {
    if (!state) return kResultFalse;

    IBStreamer streamer(state, kLittleEndian);

    // 按顺序读取并设置所有参数到控制器UI
    float val;

    streamer.readFloat(val);
    setParamNormalized(kParamSustain, val);
    streamer.readFloat(val);
    setParamNormalized(kParamProgram, val);
    streamer.readFloat(val);
    setParamNormalized(kParamExpression, val);
    streamer.readFloat(val);
    setParamNormalized(kParamVolume, val);
    streamer.readFloat(val);
    setParamNormalized(kParamLimiter, val);
    streamer.readFloat(val);
    setParamNormalized(kParamPan, val);
    streamer.readFloat(val);
    setParamNormalized(kParamChorus, val);
    streamer.readFloat(val);
    setParamNormalized(kParamReverb, val);
    streamer.readFloat(val);
    setParamNormalized(kParamPortamento, val);
    streamer.readFloat(val);
    setParamNormalized(kParamMod, val);
    streamer.readFloat(val);
    setParamNormalized(kParamPitchBend, val);
    streamer.readFloat(val);
    setParamNormalized(kParamSoftPedal, val);
    streamer.readFloat(val);
    setParamNormalized(kParamSostenuto, val);
    streamer.readFloat(val);
    setParamNormalized(kParamPhaser, val);

    return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API SimpleSynthController::setState(IBStream* state) {
    // Here you get the state of the controller
    if (!state) return kInvalidArgument;

    return kResultTrue;
}

//------------------------------------------------------------------------
tresult PLUGIN_API SimpleSynthController::getState(IBStream* state) {
    // Here you are asked to deliver the state of the controller (if needed)
    // Note: the real state of your plug-in is saved in the processor
    return kResultTrue;
}

//------------------------------------------------------------------------
IPlugView* PLUGIN_API SimpleSynthController::createView(FIDString name) {
    // Here the Host wants to open your editor (if you have one)
    if (FIDStringsEqual(name, ViewType::kEditor)) {
        // create your editor here and return a IPlugView ptr of it
        auto* view = new VSTGUI::VST3Editor(this, "view", "editor.uidesc");
        view->setDelegate(editorDelegate.get());
        return view;
    }
    return nullptr;
}
//------------------------------------------------------------------------
tresult PLUGIN_API SimpleSynthController::getMidiControllerAssignment(int32 busIndex, int16 channel, CtrlNumber midiControllerNumber, ParamID& id) {
    switch (midiControllerNumber) {
        case ControllerNumbers::kCtrlVolume:
            id = SimpleSynthParams::kParamVolume;
            return kResultTrue;
        case ControllerNumbers::kCtrlModWheel:
            id = SimpleSynthParams::kParamMod;
            return kResultTrue;
        case ControllerNumbers::kCtrlExpression:
            id = SimpleSynthParams::kParamExpression;
            return kResultTrue;
        case ControllerNumbers::kCtrlPan:
            id = SimpleSynthParams::kParamPan;
            return kResultTrue;
        case ControllerNumbers::kCtrlPortaTime:
            id = SimpleSynthParams::kParamPortamento;
            return kResultTrue;
        case ControllerNumbers::kCtrlEff3Depth:
            id = SimpleSynthParams::kParamChorus;
            return kResultTrue;
        case ControllerNumbers::kCtrlEff1Depth:
            id = SimpleSynthParams::kParamReverb;
            return kResultTrue;
        case ControllerNumbers::kCtrlEff5Depth:
            id = SimpleSynthParams::kParamPhaser;
            return kResultTrue;
        case ControllerNumbers::kCtrlSustainOnOff:
            id = SimpleSynthParams::kParamSustain;
            return kResultTrue;
        case ControllerNumbers::kCtrlSoftPedalOnOff:
            id = SimpleSynthParams::kParamSoftPedal;
            return kResultTrue;
        case ControllerNumbers::kCtrlSustenutoOnOff:
            id = SimpleSynthParams::kParamSostenuto;
            return kResultTrue;
        case ControllerNumbers::kPitchBend:
            id = SimpleSynthParams::kParamPitchBend;
            return kResultTrue;
    }
    return kResultFalse;
}
//------------------------------------------------------------------------

// --- IUnitInfo 实现 -------------------------------------------------
int32 PLUGIN_API SimpleSynthController::getUnitCount() { return 2; }

tresult PLUGIN_API SimpleSynthController::getUnitInfo(int32 unitIndex, UnitInfo& info) {
    if (unitIndex == 0) {
        info = rootUnitInfo;
        return kResultOk;
    }
    if (unitIndex == 1) {
        info = gmUnitInfo;
        return kResultOk;
    }
    return kResultFalse;
}

int32 PLUGIN_API SimpleSynthController::getProgramListCount() { return 2; }

tresult PLUGIN_API SimpleSynthController::getProgramListInfo(int32 listIndex, ProgramListInfo& info) {
    if (listIndex == 0) {
        info = programListInfoGM;
        return kResultOk;
    }
    return kResultFalse;
}

tresult PLUGIN_API SimpleSynthController::getProgramName(ProgramListID listId, int32 programIndex, String128 name) {
    if (listId == programListInfoGM.id) {
        if (programIndex >= 0 && programIndex < 128) {
            setString128(name, LANG, yzrilyzr_lang::String("midi.program.") + programIndex);
        } else if (programIndex == 128) {
            setString128(name, LANG, "midi.drumset");
        }
        return kResultOk;
    }
    return kResultFalse;
}

tresult PLUGIN_API SimpleSynthController::getProgramInfo(ProgramListID listId, int32 programIndex, Steinberg::Vst::CString attributeId, String128 attributeValue) {
    // 本插件不提供额外属性
    return kResultFalse;
}

tresult PLUGIN_API SimpleSynthController::hasProgramPitchNames(ProgramListID listId, int32 programIndex) {
    if (listId == programListInfoGM.id && programIndex == 128) return kResultTrue;
    return kResultFalse;  // 不支持音高名称
}

tresult PLUGIN_API SimpleSynthController::getProgramPitchName(ProgramListID listId, int32 programIndex, int16 midiPitch, String128 name) {
    if (listId == programListInfoGM.id && programIndex == 128) {
        setString128(name, LANG, yzrilyzr_lang::String("midi.drumset.") + midiPitch);
        return kResultTrue;
    }
    return kResultFalse;
}

UnitID PLUGIN_API SimpleSynthController::getSelectedUnit() { return currentSelectedUnit; }

tresult PLUGIN_API SimpleSynthController::selectUnit(UnitID unitId) {
    if (unitId == kRootUnitId || unitId == gmUnitInfo.id) {
        currentSelectedUnit = unitId;
        auto handler = FUnknownPtr<IUnitHandler>(getComponentHandler());
        if (handler) handler->notifyUnitSelection(unitId);
        return kResultOk;
    }
    return kResultFalse;
}

tresult PLUGIN_API SimpleSynthController::getUnitByBus(MediaType type, BusDirection dir, int32 busIndex, int32 channel, UnitID& unitId) {
    if (type == MediaTypes::kEvent && dir == BusDirections::kInput && busIndex == 0) {
        unitId = kRootUnitId;
        return kResultOk;
    }
    return kResultFalse;
}

tresult PLUGIN_API SimpleSynthController::setUnitProgramData(int32 listOrUnitId, int32 programIndex, IBStream* data) {
    // 本插件不支持从流加载单元预设数据
    return kResultFalse;
}
}  // namespace yzrilyzr_simplesynth_vst