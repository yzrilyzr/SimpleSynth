//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#include "processor.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "base/source/fstreamer.h"
#include "cids.h"
#include "events/ChannelEvent.h"
#include "parameters.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "util/MIDIFile.h"

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_util;

namespace yzrilyzr_SWS_vst {

SWSProcessor::SWSProcessor() {
    setControllerClass(kSWSControllerUID);
    patch = mksp<SWS::SWSPatch>();
    instrument = mksp<SWS::SWSInstrument>(patch);
    mixer = mksp<Mixer>(256);
    mixer->setSampleRate(48000);
    mixer->getGlobalConfig().setInstrumentProvider(instrument);
    patch->setPreset(0);
}

SWSProcessor::~SWSProcessor() {}

tresult PLUGIN_API SWSProcessor::initialize(FUnknown* context) {
    tresult result = AudioEffect::initialize(context);
    if (result != kResultOk) return result;
    addAudioOutput(STR16("Stereo Out"), SpeakerArr::kStereo);
    addEventInput(STR16("MIDI In"), 1);
    return kResultOk;
}

tresult PLUGIN_API SWSProcessor::terminate() {
    mixer->reset();
    return AudioEffect::terminate();
}

tresult PLUGIN_API SWSProcessor::setActive(TBool state) {
    tresult result = AudioEffect::setActive(state);
    if (result != kResultOk) return result;
    if (!state) {
        mixer->sendInstantEvent(mkup<ChannelControl>(chID, MIDIFile::CC::ALL_NOTES_OFF, 127));
    }
    return kResultOk;
}

void SWSProcessor::applyProgram(int program) {
    currentProgram = std::max(0, std::min(SWS::kPresetCount - 1, program));
    patch->setPreset(currentProgram);
    mixer->sendInstantEvent(mkup<ProgramChange>(chID, currentProgram));
    applyPerformanceParams();
}

void SWSProcessor::applyPerformanceParams() {
    auto cc = [&](int32 num, float v) {
        mixer->sendInstantEvent(mkup<ChannelControl>(chID, num,
                                                    static_cast<uint8_t>(v * 127.f)));
    };
    cc(MIDIFile::CC::VOLUME, patch->get(SWS::kVolume));
    cc(MIDIFile::CC::EXPRESSION, patch->get(SWS::kExpression));
    cc(MIDIFile::CC::PAN, patch->get(SWS::kPan));
    cc(MIDIFile::CC::MODULATION, patch->get(SWS::kModWheel));
    cc(MIDIFile::CC::SUSTAIN_SWITCH, patch->get(SWS::kSustain));

    ChannelConfig& cfg = mixer->getMIDIChannel(chID)->getConfig();
    cfg.PitchBendRange = patch->map(SWS::kPitchBendRange, 0.f, 12.f);
    cfg.MonoMode = patch->get(SWS::kMono) > 0.5f;
    cfg.Legato = patch->get(SWS::kGlideMode) > 0.5f;
    cfg.Portamento = patch->get(SWS::kGlide) > 0.f;
    cfg.PortamentoTime = patch->get(SWS::kGlide);
    mixer->setVoiceLimit(static_cast<int32_t>(patch->map(SWS::kVoiceLimit, 1.f, 64.f)));
}

void SWSProcessor::pushAllParameters(ProcessData& data) {
    if (!data.outputParameterChanges) return;
    for (int i = 0; i < SWS::g_paramCount; i++) {
        int32 index = -1;
        IParamValueQueue* q = data.outputParameterChanges->addParameterData(
            SWS::kParamFirst + i, index);
        if (q) {
            int32 point = -1;
            q->addPoint(0, patch->getI(i), point);
        }
    }
    int32 index = -1;
    IParamValueQueue* q = data.outputParameterChanges->addParameterData(
        SWS::kParamProgram, index);
    if (q) {
        int32 point = -1;
        q->addPoint(0, static_cast<ParamValue>(currentProgram) /
                           std::max(1, SWS::kPresetCount - 1), point);
    }
}

void SWSProcessor::processParameter(ProcessData& data) {
    if (!data.inputParameterChanges) return;
    int32 count = data.inputParameterChanges->getParameterCount();
    for (int32 i = 0; i < count; i++) {
        IParamValueQueue* queue = data.inputParameterChanges->getParameterData(i);
        if (!queue) continue;
        ParamValue value;
        int32 offset;
        int32 points = queue->getPointCount();
        if (points <= 0 || queue->getPoint(points - 1, offset, value) != kResultOk) continue;
        ParamID id = queue->getParameterId();

        if (id == SWS::kParamProgram) {
            int program = static_cast<int>(std::round(value * (SWS::kPresetCount - 1)));
            if (program != currentProgram) {
                applyProgram(program);
                pushAllParameters(data);
            }
            continue;
        }
        int idx = SWS::paramIndex(id);
        if (idx < 0 || idx >= SWS::g_paramCount) continue;
        patch->setI(idx, static_cast<float>(value));
        if (idx < 20) applyPerformanceParams();
    }
}

void SWSProcessor::processEvent(ProcessData& data) {
    if (!data.inputEvents) return;
    for (int32 i = 0; i < data.inputEvents->getEventCount(); i++) {
        Event event;
        if (data.inputEvents->getEvent(i, event) != kResultOk) continue;
        switch (event.type) {
            case Event::kNoteOnEvent:
                mixer->sendInstantEvent(mkup<NoteOn>(
                    chID, event.noteOn.pitch, event.noteOn.velocity));
                break;
            case Event::kNoteOffEvent:
                mixer->sendInstantEvent(mkup<NoteOff>(
                    chID, event.noteOff.pitch, event.noteOff.velocity));
                break;
            case Event::kPolyPressureEvent:
                mixer->sendInstantEvent(mkup<NotePressure>(
                    chID, event.polyPressure.pitch, event.polyPressure.pressure));
                break;
            default:
                break;
        }
    }
}

tresult PLUGIN_API SWSProcessor::process(ProcessData& data) {
    processParameter(data);
    processEvent(data);

    int32 samples = data.numSamples;
    if (samples > 0 && data.numOutputs > 0) {
        AudioBusBuffers& bus = data.outputs[0];
        mixer->setBufferLimit(samples);
        if (!mixer->hasData()) {
            bus.silenceFlags = 0b11;
            if (data.symbolicSampleSize == kSample32) {
                for (int32 ch = 0; ch < bus.numChannels; ch++) {
                    std::memset(bus.channelBuffers32[ch], 0, sizeof(Sample32) * samples);
                }
            }
            return kResultOk;
        }
        bus.silenceFlags = 0;
        mixer->mix();
        if (data.symbolicSampleSize == kSample32) {
            for (int32 ch = 0; ch < bus.numChannels && ch < 2; ch++) {
                std::memcpy(bus.channelBuffers32[ch], mixer->getOutput(ch),
                            sizeof(Sample32) * samples);
            }
        } else if (data.symbolicSampleSize == kSample64) {
            for (int32 ch = 0; ch < bus.numChannels && ch < 2; ch++) {
                const u_sample* src = mixer->getOutput(ch);
                for (int32 i = 0; i < samples; i++) {
                    bus.channelBuffers64[ch][i] = static_cast<Sample64>(src[i]);
                }
            }
        }
    }
    return kResultOk;
}

tresult PLUGIN_API SWSProcessor::setupProcessing(ProcessSetup& setup) {
    tresult result = AudioEffect::setupProcessing(setup);
    if (result != kResultOk) return result;
    mixer->setSynthMode(IMixer::MODE_SINGLE_THREAD, -1);
    mixer->setBufferSize(setup.maxSamplesPerBlock);
    mixer->setSampleRate(setup.sampleRate);
    return kResultOk;
}

tresult PLUGIN_API SWSProcessor::canProcessSampleSize(int32 symbolicSampleSize) {
    return (symbolicSampleSize == kSample32 || symbolicSampleSize == kSample64)
               ? kResultTrue
               : kResultFalse;
}

tresult PLUGIN_API SWSProcessor::setState(IBStream* state) {
    if (!state) return kInvalidArgument;
    IBStreamer streamer(state, kLittleEndian);
    mixer->reset();

    int32 program = 0;
    if (streamer.readInt32(program) == false) program = 0;
    patch->setPreset(program);
    currentProgram = program;

    for (int i = 0; i < SWS::g_paramCount; i++) {
        float value;
        if (streamer.readFloat(value)) patch->setI(i, value);
    }
    mixer->sendInstantEvent(mkup<ProgramChange>(chID, currentProgram));
    applyPerformanceParams();
    return kResultOk;
}

tresult PLUGIN_API SWSProcessor::getState(IBStream* state) {
    if (!state) return kInvalidArgument;
    IBStreamer streamer(state, kLittleEndian);
    streamer.writeInt32(currentProgram);
    for (int i = 0; i < SWS::g_paramCount; i++) {
        streamer.writeFloat(patch->getI(i));
    }
    return kResultOk;
}

}  // namespace yzrilyzr_SWS_vst
