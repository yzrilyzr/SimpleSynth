//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#pragma once

#include "SWSPatch.h"
#include "SWSWavetable.h"
#include "SimpleSynth.h"
#include "dsp/BiquadIIR.h"
#include "dsp/Chorus.h"
#include "dsp/Delayer.h"
#include "dsp/Freeverb.h"
#include "dsp/Oscillator.h"
#include "dsp/Phaser.h"
#include "dsp/RingBuffer.h"
#include "events/NoteData.hpp"
#include "interface/NoteProcessor.h"
#include "synth/enveloper/AHDSREnvelop.h"
#include "synth/osc/noise/NoiseSrc.h"
#include "synth/osc/sampler/WaveSampler.h"
#include "synth/util/EnvUtil.h"

namespace SWS {

// Keep these in sync with SOURCE_NAMES / DEST_NAMES in tools/generate.py.
enum ModSource {
    kSrcNone = 0,
    kSrcVelocity,
    kSrcNote,
    kSrcAftertouch,
    kSrcModWheel,
    kSrcPitchBend,
    kSrcMacro1,
    kSrcMacro2,
    kSrcMacro3,
    kSrcMacro4,
    kSrcLfo1,
    kSrcLfo2,
    kSrcEnv1,
    kSrcEnv2,
    kSrcNoise,
    kSrcConstant,
    kModSourceCount
};
enum ModDest {
    kDstNone = 0,
    kDstOscAWTPos,
    kDstOscBWTPos,
    kDstOscAPitch,
    kDstOscBPitch,
    kDstOscALevel,
    kDstOscBLevel,
    kDstOscAWarp,
    kDstOscBWarp,
    kDstFilter1Cutoff,
    kDstFilter1Reso,
    kDstFilter2Cutoff,
    kDstFilter2Reso,
    kDstFilterMix,
    kDstPitch,
    kDstAmp,
    kDstPan,
    kDstLfo1Rate,
    kDstLfo2Rate,
    kDstEnv1Attack,
    kDstEnv2Attack,
    kDstNoiseLevel,
    kDstMasterTune,
    kDstFilter1Drive,
    kModDestCount
};

struct EnvState {
    float stageValue = 0.f;
};
struct LfoState {
    float value = 0.f;
    float lastStep = -1.f;
    uint32_t rng = 0;
};
struct FilterState {
    float ic1 = 0.f, ic2 = 0.f, ic1b = 0.f, ic2b = 0.f;
    yzrilyzr_dsp::RingBufferSample comb;
};
struct VoiceState {
    LfoState lfo[2];
    FilterState filter[2];
    float oscPhaseB = 0.f;
    float noise = 0.f;
    float noiseLp = 0.f;
    float noiseLp2 = 0.f;
    uint32_t rng = 0;
    float keytrack[2] = {1.f, 1.f};
};

/**
 * Per-voice state cache. All derived values (pow/exp, parameter lookups,
 * modulation routing) are computed once per audio block in updateCache()
 * instead of once per sample. This is what keeps large polyphony affordable.
 */
struct RuntimeCache {
    // oscillators
    int wt[2] = {0, 0};
    float wtPos[2] = {0.f, 0.f};
    int warp[2] = {0, 0};
    float warpAmt[2] = {0.f, 0.f};
    int unison[2] = {1, 1};
    float unisonRatio[2][16] = {{}};
    float unisonPhase[2][16] = {{}};
    float phaseOffset[2] = {0.f, 0.f};
    float pitchMul[2] = {1.f, 1.f};
    float level[2] = {0.f, 0.f};
    bool oscOn[2] = {true, true};
    bool syncB = false;
    // noise
    bool noiseOn = false;
    int noiseType = 0;
    float noiseLevel = 0.f;
    // filters
    bool filterOn[2] = {true, false};
    int filterType[2] = {0, 0};
    float cutoffHz[2] = {1000.f, 1000.f};
    float reso[2] = {0.f, 0.f};
    float drive[2] = {0.f, 0.f};
    float keytrackAmt[2] = {0.f, 0.f};
    float env1Amt[2] = {0.5f, 0.5f};
    float env2Amt[2] = {0.5f, 0.5f};
    float lfo1Amt[2] = {0.5f, 0.5f};
    float velAmt[2] = {0.5f, 0.5f};
    int filterRoute = 0;
    float filterMix = 0.5f;
    // LFOs
    float lfoRate[2] = {1.f, 1.f};
    float lfoDelay[2] = {0.f, 0.f};
    float lfoSmooth[2] = {0.f, 0.f};
    int lfoShape[2] = {0, 0};
    float lfoPhase[2] = {0.f, 0.f};
    // modulation matrix
    int modSrc[16] = {};
    int modDst[16] = {};
    float modAmt[16] = {};
    // global
    float volume = 0.8f;
    float expression = 1.f;
    float masterTune = 0.f;
};

/**
 * Voice / channel processor built from SimpleSynth framework modules:
 * WaveSampler (wavetable playback), SimpleDetuner (unison), NoiseSrc,
 * AHDSREnvelop (envelopes), Arctan/Foldback wrappers and PostProcessDSP (FX).
 * Only Serum-specific parts (2-D wavetable morph, warp modes, modulation
 * matrix, LFOs, multimode filter) are implemented here.
 */
class SWSVoice : public yzrilyzr_simplesynth::NoteProcessor, public yzrilyzr_simplesynth::NoteData<VoiceState> {
    NO_DEFAULT_COPY(SWSVoice)
   public:
    explicit SWSVoice(u_sp<SWSPatch> patch);
    ~SWSVoice() override = default;

    void init(yzrilyzr_simplesynth::ChannelConfig& cfg) override;
    u_sample getAmp(const yzrilyzr_simplesynth::Note& note) const override;
    bool noMoreData(const yzrilyzr_simplesynth::Note& note) const override;
    void postProcess(u_sample* input, u_index length) override;
    yzrilyzr_simplesynth::NoteProcPtr clone() const override;
    yzrilyzr_lang::String toString() const override;
    U_CLASS_INFO(SWSVoice)

   protected:
    VoiceState* init(VoiceState* data, const yzrilyzr_simplesynth::Note& note) const override;

   private:
    u_sp<SWSPatch> patch;
    u_sample_rate sampleRate = 48000;
    RuntimeCache cache;
    mutable yzrilyzr_simplesynth::Note scratchNote;

    // SimpleSynth framework modules
    u_sp<MorphWavetableProvider> providerA;
    u_sp<MorphWavetableProvider> providerB;
    u_sp<yzrilyzr_simplesynth::WaveSampler> samplerA;
    u_sp<yzrilyzr_simplesynth::WaveSampler> samplerB;
    u_sp<yzrilyzr_simplesynth::NoiseSrc> noiseSrc;
    u_sp<yzrilyzr_simplesynth::AHDSREnvelop> env1;
    u_sp<yzrilyzr_simplesynth::AHDSREnvelop> env2;

    // SimpleDSP effects
    u_sp<yzrilyzr_dsp::Chorus> hyperA;
    u_sp<yzrilyzr_dsp::Chorus> hyperB;
    u_sp<yzrilyzr_dsp::Chorus> chorus;
    u_sp<yzrilyzr_dsp::Phaser> phaser;
    u_sp<yzrilyzr_dsp::Delayer> flanger;
    u_sp<yzrilyzr_dsp::Delayer> delay;
    u_sp<yzrilyzr_dsp::Freeverb> reverb;
    u_sp<yzrilyzr_dsp::BiquadIIR> eqLow;
    u_sp<yzrilyzr_dsp::BiquadIIR> eqMid;
    u_sp<yzrilyzr_dsp::BiquadIIR> eqHigh;
    u_sp<yzrilyzr_dsp::BiquadIIR> outFilter;
    float lastFxSig = -1.f;
    float compEnv = 0.f;

    void updateCache();
    float lfoValue(const yzrilyzr_simplesynth::Note& note, LfoState& st, int idx) const;
    float filterSample(const yzrilyzr_simplesynth::Note& note, FilterState& st, float input, int idx, float cutoffHz) const;
    float oscillator(const yzrilyzr_simplesynth::Note& note, VoiceState& st, const yzrilyzr_simplesynth::WaveSampler& sampler, int idx, float fmInput, float pitchMod, float wtMod, float warpMod,
                     float levelMod) const;
    void configureFx();
};

}  // namespace SWS
