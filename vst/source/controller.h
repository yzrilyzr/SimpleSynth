//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#pragma once

#include "SimpleSynthEditorDelegate.h"
#include "base/source/fobject.h"
#include "memory"
#include "pluginterfaces/base/fplatform.h"
#include "pluginterfaces/base/ftypes.h"
#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/vsttypes.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "util/Lang.h"

namespace yzrilyzr_simplesynth_vst{
	enum SimpleSynthParams : Steinberg::Vst::ParamID{
		kParamSustain				=100,  // Sustain 开关参数
		kParamProgram				=101,  // MIDI 乐器号
		kParamExpression			=102,  // MIDI 表情
		kParamVolume				=104,  // 音量
		kParamLimiter				=105,  // 限制器
		kParamPan					=106,
		kParamChorus				=107,
		kParamReverb				=108,
		kParamPortamento			=109,
		kParamMod					=110,
		kParamPitchBend				=111,
		kParamSoftPedal				=112,
		kParamLoadTime				=113,
		kParamSostenuto				=114,
		kParamPhaser				=115,
		kProgramSelectorBaseTag=10000
	};

//------------------------------------------------------------------------
//  SimpleSynthController
//------------------------------------------------------------------------
	class SimpleSynthController : public Steinberg::Vst::EditControllerEx1, public Steinberg::Vst::IMidiMapping, public Steinberg::Vst::IUnitInfo{
		public:
		//------------------------------------------------------------------------
		SimpleSynthController()=default;
		~SimpleSynthController() SMTG_OVERRIDE=default;

		// Create function
		static Steinberg::FUnknown * createInstance(void * /*context*/){
			return (Steinberg::Vst::IEditController *)new SimpleSynthController;
		}

		//--- from IPluginBase -----------------------------------------------
		Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown * context) SMTG_OVERRIDE;
		Steinberg::tresult PLUGIN_API terminate() SMTG_OVERRIDE;

		//--- from EditController --------------------------------------------
		Steinberg::tresult PLUGIN_API setComponentState(Steinberg::IBStream * state) SMTG_OVERRIDE;
		Steinberg::IPlugView * PLUGIN_API createView(Steinberg::FIDString name) SMTG_OVERRIDE;
		Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream * state) SMTG_OVERRIDE;
		Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream * state) SMTG_OVERRIDE;
		
		//--- from IMidiMapping --------------------------------------------
		Steinberg::tresult PLUGIN_API getMidiControllerAssignment(Steinberg::int32 busIndex, Steinberg::int16 channel,
													   Steinberg::Vst::CtrlNumber midiControllerNumber, Steinberg::Vst::ParamID & id/*out*/) SMTG_OVERRIDE;

		//--- from IUnitInfo --------------------------------------------
		Steinberg::int32 PLUGIN_API getUnitCount() override;
		Steinberg::tresult PLUGIN_API getUnitInfo(Steinberg::int32 unitIndex, Steinberg::Vst::UnitInfo & info) override;
		Steinberg::int32 PLUGIN_API getProgramListCount() override;
		Steinberg::tresult PLUGIN_API getProgramListInfo(Steinberg::int32 listIndex, Steinberg::Vst::ProgramListInfo & info) override;
		Steinberg::tresult PLUGIN_API getProgramName(Steinberg::Vst::ProgramListID listId, Steinberg::int32 programIndex, Steinberg::Vst::String128 name) override;
		Steinberg::tresult PLUGIN_API getProgramInfo(Steinberg::Vst::ProgramListID listId, Steinberg::int32 programIndex, Steinberg::Vst::CString attributeId, Steinberg::Vst::String128 attributeValue) override;
		Steinberg::tresult PLUGIN_API hasProgramPitchNames(Steinberg::Vst::ProgramListID listId, Steinberg::int32 programIndex) override;
		Steinberg::tresult PLUGIN_API getProgramPitchName(Steinberg::Vst::ProgramListID listId, Steinberg::int32 programIndex, Steinberg::int16 midiPitch, Steinberg::Vst::String128 name) override;
		Steinberg::Vst::UnitID PLUGIN_API getSelectedUnit() override;
		Steinberg::tresult PLUGIN_API selectUnit(Steinberg::Vst::UnitID unitId) override;
		Steinberg::tresult PLUGIN_API getUnitByBus(Steinberg::Vst::MediaType type, Steinberg::Vst::BusDirection dir, Steinberg::int32 busIndex, Steinberg::int32 channel, Steinberg::Vst::UnitID & unitId) override;
		Steinberg::tresult PLUGIN_API setUnitProgramData(Steinberg::int32 listOrUnitId, Steinberg::int32 programIndex, Steinberg::IBStream * data) override;
		//---Interface---------
		DEFINE_INTERFACES
			// Here you can add more supported VST3 interfaces
			// DEF_INTERFACE (Vst::IXXX)
				DEF_INTERFACE(Steinberg::Vst::IMidiMapping)
				DEF_INTERFACE(Steinberg::Vst::IUnitInfo)
			END_DEFINE_INTERFACES(Steinberg::Vst::EditController)
			DELEGATE_REFCOUNT(Steinberg::Vst::EditController)

		//------------------------------------------------------------------------
		protected:
		yzrilyzr_util::Lang LANG;
		std::unique_ptr<SimpleSynthEditorDelegate> editorDelegate;
		Steinberg::Vst::UnitInfo rootUnitInfo;
		Steinberg::Vst::UnitInfo gmUnitInfo;
		Steinberg::Vst::ProgramListInfo programListInfoGM;
		Steinberg::Vst::UnitID currentSelectedUnit;

		void initProgramsAndUnits();
	};

	//------------------------------------------------------------------------
} // namespace yzrilyzr_simplesynth_vst
