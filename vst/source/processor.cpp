//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#include "cids.h"
#include "processor.h"
#include "Mixer.h"
#include "base/source/fstreamer.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "events/ChannelEvent.h"
#include "controller.h"
#include "util/MIDIFile.h"
#include "dsp/Chorus.h"
#include "dsp/Freeverb.h"
#include "dsp/Phaser.h"

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_util;

namespace yzrilyzr_simplesynth_vst{
//------------------------------------------------------------------------
// SimpleSynthProcessor
//------------------------------------------------------------------------
	SimpleSynthProcessor::SimpleSynthProcessor(){
		setControllerClass(kSimpleSynthControllerUID);
		mixer=mksp<Mixer>(256);
		mixer->setSampleRate(48000);
	}

	//------------------------------------------------------------------------
	SimpleSynthProcessor::~SimpleSynthProcessor(){}

	//------------------------------------------------------------------------
	tresult PLUGIN_API SimpleSynthProcessor::initialize(FUnknown * context){
		tresult result=AudioEffect::initialize(context);
		if(result != kResultOk){
			return result;
		}
		addAudioOutput(STR16("MixerOut"), Steinberg::Vst::SpeakerArr::kStereo);
		addEventInput(STR16("MIDIEventIn"), 1);
		return kResultOk;
	}

	//------------------------------------------------------------------------
	tresult PLUGIN_API SimpleSynthProcessor::terminate(){
		mixer->reset();
		return AudioEffect::terminate();
	}

	//------------------------------------------------------------------------
	tresult PLUGIN_API SimpleSynthProcessor::setActive(TBool state){
		tresult result=AudioEffect::setActive(state);
		if(result != kResultOk){
			return result;
		}
		if(!state){
			for(auto & p : mixer->getAllChannels()){
				mixer->sendInstantEvent(mkup< ChannelControl>(chID, MIDIFile::CC::ALL_NOTES_OFF, 127));
			}
		}
		return kResultOk;
	}

	void SimpleSynthProcessor::processParameter(Vst::ProcessData & data){
		if(data.inputParameterChanges){
			int32 numParamsChanged=data.inputParameterChanges->getParameterCount();
			for(int32 index=0; index < numParamsChanged; index++){
				if(auto * paramQueue=data.inputParameterChanges->getParameterData(index)){
					Vst::ParamValue value;
					int32 sampleOffset;
					int32 numPoints=paramQueue->getPointCount();
					if(paramQueue->getPoint(numPoints - 1, sampleOffset, value) == kResultOk){
						ParamID id=paramQueue->getParameterId();

						// 保存到成员变量
						if(id == kParamSustain) paramSustain=value;
						else if(id == kParamProgram) paramProgram=value;
						else if(id == kParamExpression) paramExpression=value;
						else if(id == kParamVolume) paramVolume=value;
						else if(id == kParamLimiter) paramLimiter=value;
						else if(id == kParamPan) paramPan=value;
						else if(id == kParamChorus) paramChorus=value;
						else if(id == kParamReverb) paramReverb=value;
						else if(id == kParamPortamento) paramPortamento=value;
						else if(id == kParamMod) paramMod=value;
						else if(id == kParamPitchBend) paramPitchBend=value;
						else if(id == kParamSoftPedal) paramSoftPedal=value;
						else if(id == kParamSostenuto) paramSostenuto=value;
						else if(id == kParamPhaser) paramPhaser=value;

						// 原有逻辑
						switch(id){
							case kParamSustain:
							{
								mixer->sendInstantEvent(mkup < ChannelControl>(chID, MIDIFile::CC::SUSTAIN_SWITCH, value > 0.5?127:0));
								break;
							}
							case kParamLimiter:
							{
								mixer->setUseLimiter(value > 0.5);
								break;
							}
							case kParamProgram:
							{
								int pc=std::round(value * 128.0);
								if(pc == 128)chID=9;
								else chID=0;
								mixer->sendInstantEvent(mkup < ProgramChange>(chID, static_cast<s_program_id>(pc)));
								break;
							}
							case kParamExpression:
							{
								mixer->sendInstantEvent(mkup < ChannelControl>(chID, MIDIFile::CC::EXPRESSION, static_cast<uint8_t>(value * 127.0)));
								break;
							}
							case kParamVolume:
							{
								mixer->sendInstantEvent(mkup < ChannelControl>(chID, MIDIFile::CC::VOLUME, static_cast<uint8_t>(value * 127.0)));
								break;
							}
							case kParamPan:
							{
								mixer->sendInstantEvent(mkup < ChannelControl>(chID, MIDIFile::CC::PAN, static_cast<uint8_t>(value * 127.0)));
								break;
							}
							case kParamChorus:
							{
								u_index numChannels=mixer->getOutputChannelCount();
								for(u_index i=0;i < numChannels;i++){
									mixer->getMIDIChannel(chID)->getChorus(i).wetRatio=value;
								}
								break;
							}
							case kParamReverb:
							{
								u_index numChannels=mixer->getOutputChannelCount();
								for(u_index i=0;i < numChannels;i++){
									mixer->getMIDIChannel(chID)->getReverb(i).wetRatio=value;
								}
								break;
							}
							case kParamPhaser:
							{
								u_index numChannels=mixer->getOutputChannelCount();
								for(u_index i=0;i < numChannels;i++){
									mixer->getMIDIChannel(chID)->getPhaser(i).wetRatio=value;
								}
								break;
							}
							case kParamPortamento:
							{
								if(value == 0){
									mixer->sendInstantEvent(mkup < ChannelControl>(chID, MIDIFile::CC::PORTAMENTO_SWITCH, 0));
								} else{
									mixer->sendInstantEvent(mkup < ChannelControl>(chID, MIDIFile::CC::PORTAMENTO_SWITCH, 127));
									mixer->sendInstantEvent(mkup < ChannelControl>(chID, MIDIFile::CC::PORTAMENTO_TIME, static_cast<uint8_t>(value * 127.0)));
								}
								break;
							}
							case kParamMod:
							{
								mixer->sendInstantEvent(mkup < ChannelControl>(chID, MIDIFile::CC::MODULATION, static_cast<uint8_t>(value * 127.0)));
								break;
							}
							case kParamPitchBend:
							{
								mixer->sendInstantEvent(mkup < ChannelPitchBend>(chID, value - 0.5));
								break;
							}
							case kParamSoftPedal:
							{
								mixer->sendInstantEvent(mkup < ChannelControl>(chID, MIDIFile::CC::SOFT_PEDAL_SWITCH, value > 0.5?127:0));
								break;
							}
							case kParamSostenuto:
							{
								mixer->sendInstantEvent(mkup < ChannelControl>(chID, MIDIFile::CC::SOSTENUTO_SWITCH, value > 0.5?127:0));
								break;
							}
						}
					}
				}
			}
		}
	}

	void SimpleSynthProcessor::processEvent(Vst::ProcessData & data){
		if(data.inputEvents){
			for(int i=0; i < data.inputEvents->getEventCount(); ++i){
				Vst::Event event;
				if(data.inputEvents->getEvent(i, event) == kResultOk){
					if(event.type == Steinberg::Vst::Event::EventTypes::kNoteOnEvent){
						NoteOnEvent & e=event.noteOn;
						mixer->sendInstantEvent(mkup < NoteOn>(chID, e.pitch, e.velocity));
					} else if(event.type == Steinberg::Vst::Event::EventTypes::kNoteOffEvent){
						NoteOffEvent & e=event.noteOff;
						mixer->sendInstantEvent(mkup < NoteOff>(chID, e.pitch, e.velocity));
					} else if(event.type == Steinberg::Vst::Event::EventTypes::kPolyPressureEvent){
						PolyPressureEvent & e=event.polyPressure;
						mixer->sendInstantEvent(mkup < NotePressure>(chID, e.pitch, e.pressure));
					}
				}
			}
		}
	}

	//------------------------------------------------------------------------
	tresult PLUGIN_API SimpleSynthProcessor::process(Vst::ProcessData & data){
		processParameter(data);
		processEvent(data);
		auto cbkSamples=data.numSamples;
		if(cbkSamples > 0 && data.numOutputs > 0){
			auto & bus=data.outputs[0];
			auto numChannels=bus.numChannels;
			auto sampleRate=mixer->getSampleRate();
			if(numChannels > 0 && numChannels <= mixer->getOutputChannelCount()){
				mixer->setBufferLimit(cbkSamples);

				if(!mixer->hasData()){
					bus.silenceFlags=0b11;
					if(data.symbolicSampleSize == kSample32){
						for(Steinberg::int32 ch=0;ch < numChannels;ch++){
							memset(bus.channelBuffers32[ch], 0, 4 * cbkSamples);
						}
					} else if(data.symbolicSampleSize == kSample64){
						for(Steinberg::int32 ch=0;ch < numChannels;ch++){
							memset(bus.channelBuffers64[ch], 0, 8 * cbkSamples);
						}
					}
					return kResultOk;
				}
				bus.silenceFlags=0;
				mixer->mix();
				float time=mixer->getProcessTime() / mixer->getProcessStandardTime();
				if(data.outputParameterChanges){
					Vst::IParamValueQueue * paramQueue=nullptr;
					int32 index=-1;
					paramQueue=data.outputParameterChanges->getParameterData(index);
					if(!paramQueue){
						paramQueue=data.outputParameterChanges->addParameterData(kParamLoadTime, index);
					}
					int32 pointIndex=-1;
					paramQueue->addPoint(0, time, pointIndex);
				}
				int size=sizeof(u_sample);
			#ifdef DSP_SINGLE_PRECISION
				if(data.symbolicSampleSize == kSample32){
					for(Steinberg::int32 ch=0;ch < numChannels;ch++){
						auto out=bus.channelBuffers32[ch];
						memcpy(out, mixer->getOutput(ch), cbkSamples * size);
					}
				} else if(data.symbolicSampleSize == kSample64){
					for(Steinberg::int32 ch=0;ch < numChannels;ch++){
						auto out=bus.channelBuffers64[ch];
						auto mx=mixer->getOutput(ch);
						for(Steinberg::int32 i=0;i < cbkSamples;i++){
							out[i]=(Sample64)mx[i];
						}
					}
				}
			#endif
			#ifdef DSP_DOUBLE_PRECISION
				if(data.symbolicSampleSize == kSample32){
					u_sample * tmp=new u_sample[cbkSamples];
					for(Steinberg::int32 ch=0;ch < numChannels;ch++){
						auto out=bus.channelBuffers32[ch];
						fifoBuffer[ch].read(tmp, 0, cbkSamples);
						fifoBuffer[ch].compact();
						for(Steinberg::int32 i=0;i < cbkSamples;i++){
							out[i]=(Sample32)tmp[i];
						}
					}
					delete[] tmp;
				} else if(data.symbolicSampleSize == kSample64){
					for(Steinberg::int32 ch=0;ch < numChannels;ch++){
						auto out=bus.channelBuffers64[ch];
						fifoBuffer[ch].read(out, 0, cbkSamples);
						fifoBuffer[ch].compact();
					}
				}
			#endif
			}
		}
		return kResultOk;
	}

	//------------------------------------------------------------------------
	tresult PLUGIN_API SimpleSynthProcessor::setupProcessing(Vst::ProcessSetup & newSetup){
		Steinberg::tresult result=AudioEffect::setupProcessing(newSetup);
		if(result != Steinberg::kResultOk) return result;
		mixer->setSynthMode(IMixer::MODE_THREAD_POOL, -1);
		mixer->setBufferSize(newSetup.maxSamplesPerBlock);
		mixer->setSampleRate(newSetup.sampleRate);
		return Steinberg::kResultOk;
	}

	//------------------------------------------------------------------------
	tresult PLUGIN_API SimpleSynthProcessor::canProcessSampleSize(int32 symbolicSampleSize){
	#ifdef DSP_SINGLE_PRECISION
		if(symbolicSampleSize == Vst::kSample32)
			return kResultTrue;
	#endif
	#ifdef DSP_DOUBLE_PRECISION
		if(symbolicSampleSize == Vst::kSample64)
			return kResultTrue;
	#endif
		return kResultFalse;
	}

	//------------------------------------------------------------------------
	tresult PLUGIN_API SimpleSynthProcessor::setState(IBStream * state){
		if(!state)
			return kInvalidArgument;

		IBStreamer streamer(state, kLittleEndian);
		mixer->reset();

		// 读取参数
		streamer.readFloat(paramSustain);
		streamer.readFloat(paramProgram);
		streamer.readFloat(paramExpression);
		streamer.readFloat(paramVolume);
		streamer.readFloat(paramLimiter);
		streamer.readFloat(paramPan);
		streamer.readFloat(paramChorus);
		streamer.readFloat(paramReverb);
		streamer.readFloat(paramPortamento);
		streamer.readFloat(paramMod);
		streamer.readFloat(paramPitchBend);
		streamer.readFloat(paramSoftPedal);
		streamer.readFloat(paramSostenuto);
		streamer.readFloat(paramPhaser);

		// 应用参数
		chID=std::round(paramProgram * 128.0)==128?9:0;
		mixer->setUseLimiter(paramLimiter > 0.5f);

		mixer->sendInstantEvent(mkup<ChannelControl>(chID, MIDIFile::CC::SUSTAIN_SWITCH, paramSustain > 0.5f?127:0));
		mixer->sendInstantEvent(mkup<ProgramChange>(chID, static_cast<s_program_id>(round(paramProgram * 127))));
		mixer->sendInstantEvent(mkup<ChannelControl>(chID, MIDIFile::CC::EXPRESSION, static_cast<uint8_t>(paramExpression * 127)));
		mixer->sendInstantEvent(mkup<ChannelControl>(chID, MIDIFile::CC::VOLUME, static_cast<uint8_t>(paramVolume * 127)));
		mixer->sendInstantEvent(mkup<ChannelControl>(chID, MIDIFile::CC::PAN, static_cast<uint8_t>(paramPan * 127)));
		mixer->sendInstantEvent(mkup<ChannelControl>(chID, MIDIFile::CC::MODULATION, static_cast<uint8_t>(paramMod * 127)));
		mixer->sendInstantEvent(mkup<ChannelPitchBend>(chID, paramPitchBend - 0.5f));
		mixer->sendInstantEvent(mkup<ChannelControl>(chID, MIDIFile::CC::SOFT_PEDAL_SWITCH, paramSoftPedal > 0.5f?127:0));
		mixer->sendInstantEvent(mkup<ChannelControl>(chID, MIDIFile::CC::SOSTENUTO_SWITCH, paramSostenuto > 0.5f?127:0));

		for(u_index i=0; i < mixer->getOutputChannelCount(); i++){
			mixer->getMIDIChannel(chID)->getChorus(i).wetRatio=paramChorus;
			mixer->getMIDIChannel(chID)->getReverb(i).wetRatio=paramReverb;
			mixer->getMIDIChannel(chID)->getPhaser(i).wetRatio=paramPhaser;
		}

		if(paramPortamento == 0){
			mixer->sendInstantEvent(mkup<ChannelControl>(chID, MIDIFile::CC::PORTAMENTO_SWITCH, 0));
		} else{
			mixer->sendInstantEvent(mkup<ChannelControl>(chID, MIDIFile::CC::PORTAMENTO_SWITCH, 127));
			mixer->sendInstantEvent(mkup<ChannelControl>(chID, MIDIFile::CC::PORTAMENTO_TIME, static_cast<uint8_t>(paramPortamento * 127)));
		}

		return kResultOk;
	}

	//------------------------------------------------------------------------
	tresult PLUGIN_API SimpleSynthProcessor::getState(IBStream * state){
		IBStreamer streamer(state, kLittleEndian);

		streamer.writeFloat(paramSustain);
		streamer.writeFloat(paramProgram);
		streamer.writeFloat(paramExpression);
		streamer.writeFloat(paramVolume);
		streamer.writeFloat(paramLimiter);
		streamer.writeFloat(paramPan);
		streamer.writeFloat(paramChorus);
		streamer.writeFloat(paramReverb);
		streamer.writeFloat(paramPortamento);
		streamer.writeFloat(paramMod);
		streamer.writeFloat(paramPitchBend);
		streamer.writeFloat(paramSoftPedal);
		streamer.writeFloat(paramSostenuto);
		streamer.writeFloat(paramPhaser);

		return kResultOk;
	}
//------------------------------------------------------------------------
} // namespace yzrilyzr_simplesynth_vst