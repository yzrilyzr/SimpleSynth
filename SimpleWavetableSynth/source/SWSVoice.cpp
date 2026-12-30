//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#include "SWSVoice.h"

#include <algorithm>
#include <cmath>

#include "dsp/FilterPassType.h"

using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_dsp;

namespace SWS {

namespace {
inline float clamp01(float v) { return std::max(0.f, std::min(1.f, v)); }
inline float clamp11(float v) { return std::max(-1.f, std::min(1.f, v)); }
inline float frac(float v) { return v - std::floor(v); }
/** Fast 2^x approximation for |x| <= 1.5 (modulation ranges). */
inline float fastPow2(float x) {
    x = std::max(-1.5f, std::min(1.5f, x));
    return 1.f + x * (0.6931472f + x * (0.2402265f + x * 0.0555041f));
}
inline float softTan(float x) {
    if (x > 4.f) return 1.f;
    if (x < -4.f) return -1.f;
    return std::tanh(x);
}
void setOscFreq(const DSPPtr& osc, float hz) {
    if (auto s = U_INSTANCE_OF(SineOscillator, osc.get())) s->freq = hz;
}
}  // namespace

SWSVoice::SWSVoice(u_sp<SWSPatch> p) : patch(std::move(p)) {
    providerA = mksp<MorphWavetableProvider>(0);
    providerB = mksp<MorphWavetableProvider>(0);
    // Framework oscillators: 1024-sample single cycle, looping.
    samplerA = mksp<WaveSampler>(1024.0, providerA, 0, 1024, 0, 1023,
                                 WaveSampler::LOOP_LOOP);
    samplerB = mksp<WaveSampler>(1024.0, providerB, 0, 1024, 0, 1023,
                                 WaveSampler::LOOP_LOOP);
    noiseSrc = mksp<NoiseSrc>();

    // Framework envelopes (public fields are refreshed once per audio block).
    auto env = [](float curve) {
        auto e = mksp<AHDSREnvelop>();
        e->aCurve = EnvUtil::Pow(curve);
        e->dCurve = EnvUtil::Pow(curve);
        e->rCurve = EnvUtil::Pow(curve);
        e->canSustain = true;
        return e;
    };
    env1 = env(1.f);
    env2 = env(1.f);

    hyperA = mksp<Chorus>(mksp<SineOscillator>(0.20f), 4.0, 0.0, 0.0);
    hyperB = mksp<Chorus>(mksp<SineOscillator>(0.27f), 6.0, 0.0, 0.0);
    chorus = mksp<Chorus>(mksp<SineOscillator>(0.30f), 6.0, 0.0, 0.0);
    phaser = mksp<Phaser>(mksp<SineOscillator>(0.25f), 1.0, 0.0, 0.0, 4);
    flanger = mksp<Delayer>(3.0, 0.0, 0.0);
    delay = mksp<Delayer>(300.0, 0.3, 0.0);
    reverb = mksp<Freeverb>(0.0, 0.8, 0.2);
    eqLow = mksp<BiquadIIR>();
    eqMid = mksp<BiquadIIR>();
    eqHigh = mksp<BiquadIIR>();
    outFilter = mksp<BiquadIIR>();
}

VoiceState* SWSVoice::init(VoiceState* data, const Note& note) const {
    if (data == nullptr) data = new VoiceState();
    data->oscPhaseB = 0.f;
    data->noise = 0.f;
    data->noiseLp = 0.f;
    data->noiseLp2 = 0.f;
    data->rng = 0x1234567u ^ (static_cast<uint32_t>(note.uniqueID) * 2654435761u);
    for (int i = 0; i < 2; i++) {
        data->lfo[i] = LfoState();
        data->lfo[i].rng = data->rng ^ (0x85ebca6bu * static_cast<uint32_t>(i + 3));
        data->filter[i].ic1 = data->filter[i].ic2 = 0.f;
        data->filter[i].ic1b = data->filter[i].ic2b = 0.f;
        data->filter[i].comb.fill(0);
        data->keytrack[i] = std::pow(2.f, (note.id - 60) / 12.f * cache.keytrackAmt[i]);
    }
    return data;
}

void SWSVoice::init(ChannelConfig& cfg) {
    sampleRate = std::max(1u, cfg.sampleRate);
    samplerA->init(cfg);
    samplerB->init(cfg);
    env1->init(cfg);
    env2->init(cfg);
    updateCache();
    configureFx();
    compEnv = 0.f;
}

/** All expensive derived values are computed here, once per audio block. */
void SWSVoice::updateCache() {
    const auto& bank = WavetableBank::instance();
    for (int i = 0; i < 2; i++) {
        const bool b = i == 1;
        SWSParam wtP = b ? kOscBWT : kOscAWT;
        SWSParam posP = b ? kOscBWTPos : kOscAWTPos;
        SWSParam warpP = b ? kOscBWarp : kOscAWarp;
        SWSParam amtP = b ? kOscBWarpAmt : kOscAWarpAmt;
        SWSParam uniP = b ? kOscBUnison : kOscAUnison;
        SWSParam detP = b ? kOscBDetune : kOscADetune;
        SWSParam sprP = b ? kOscBSpread : kOscASpread;
        SWSParam phP = b ? kOscBPhase : kOscAPhase;
        SWSParam octP = b ? kOscBOctave : kOscAOctave;
        SWSParam semiP = b ? kOscBSemi : kOscASemi;
        SWSParam fineP = b ? kOscBFine : kOscAFine;

        cache.wt[i] = patch->choice(wtP, bank.count());
        cache.wtPos[i] = patch->get(posP);
        cache.warp[i] = patch->choice(warpP, 10);
        cache.warpAmt[i] = patch->bipolar(amtP);
        cache.unison[i] = 1 + patch->choice(uniP, 16);
        cache.phaseOffset[i] = patch->get(phP);
        cache.oscOn[i] = patch->get(b ? kOscBOn : kOscAOn) > 0.5f;
        cache.level[i] = patch->get(b ? kOscBLevel : kOscALevel);

        float oct = std::round(patch->get(octP) * 4.f - 2.f);
        float semi = std::round(patch->get(semiP) * 24.f - 12.f);
        float fine = patch->get(fineP) * 200.f - 100.f;
        cache.pitchMul[i] = std::pow(2.f, (oct * 12.f + semi + fine / 100.f +
                                           patch->bipolar(kMasterTune)) / 12.f);

        float detune = patch->get(detP) * 50.f;
        float spread = patch->get(sprP);
        for (int v = 0; v < 16; v++) {
            float center = cache.unison[i] == 1
                               ? 0.f
                               : (2.f * v / static_cast<float>(cache.unison[i] - 1) - 1.f);
            float cents = detune * center + spread * center * 14.f;
            cache.unisonRatio[i][v] = std::pow(2.f, cents / 1200.f);
            cache.unisonPhase[i][v] = 0.f;
        }
    }
    cache.syncB = patch->get(kOscBSync) > 0.5f;
    cache.noiseOn = patch->get(kNoiseOn) > 0.5f;
    cache.noiseType = patch->choice(kNoiseType, 3);
    cache.noiseLevel = patch->get(kNoiseLevel);

    for (int i = 0; i < 2; i++) {
        bool b = i == 1;
        SWSParam cut = b ? kFilter2Cutoff : kFilter1Cutoff;
        SWSParam res = b ? kFilter2Reso : kFilter1Reso;
        SWSParam drv = b ? kFilter2Drive : kFilter1Drive;
        SWSParam kt = b ? kFilter2Keytrack : kFilter2Keytrack;
        cache.filterOn[i] = patch->get(b ? kFilter2On : kFilter1On) > 0.5f;
        cache.filterType[i] = patch->choice(b ? kFilter2Type : kFilter1Type, 13);
        cache.cutoffHz[i] = 20.f * std::pow(1000.f, patch->get(cut));
        cache.reso[i] = patch->get(res);
        cache.drive[i] = patch->get(drv);
        cache.keytrackAmt[i] = patch->get(kt) * 2.f - 1.f;
        cache.env1Amt[i] = patch->bipolar(b ? kFilter2Env1 : kFilter1Env1);
        cache.env2Amt[i] = patch->bipolar(b ? kFilter2Env2 : kFilter1Env2);
        cache.lfo1Amt[i] = patch->bipolar(b ? kFilter2LFO1 : kFilter1LFO1);
        cache.velAmt[i] = patch->bipolar(b ? kFilter2Vel : kFilter1Vel);
    }
    cache.filterRoute = patch->choice(kFilterRoute, 2);
    cache.filterMix = patch->get(kFilterMix);

    for (int i = 0; i < 2; i++) {
        SWSParam rate = i == 0 ? kLfo1Rate : kLfo2Rate;
        SWSParam shape = i == 0 ? kLfo1Shape : kLfo2Shape;
        SWSParam phase = i == 0 ? kLfo1Phase : kLfo2Phase;
        SWSParam smooth = i == 0 ? kLfo1Smooth : kLfo2Smooth;
        SWSParam delay = i == 0 ? kLfo1Delay : kLfo2Delay;
        cache.lfoRate[i] = patch->mapExp(rate, 0.05f, 30.f);
        cache.lfoDelay[i] = static_cast<float>(
            0.001 * std::pow(2000.0, static_cast<double>(patch->get(delay))));
        cache.lfoSmooth[i] = patch->get(smooth);
        cache.lfoShape[i] = patch->choice(shape, 6);
        cache.lfoPhase[i] = patch->get(phase);
    }

    for (int i = 0; i < 16; i++) {
        cache.modSrc[i] = patch->choice(static_cast<SWSParam>(kMod1Src + i * 3), kModSourceCount);
        cache.modDst[i] = patch->choice(static_cast<SWSParam>(kMod1Dst + i * 3), kModDestCount);
        cache.modAmt[i] = patch->bipolar(static_cast<SWSParam>(kMod1Amt + i * 3));
    }
    cache.volume = patch->get(kVolume);
    cache.expression = patch->get(kExpression);

    // refresh framework envelope parameters once per block
    auto setupEnv = [&](const u_sp<AHDSREnvelop>& e, int idx) {
        auto ms = [&](SWSParam p) {
            return static_cast<u_time_ms>(0.0015 * std::pow(3000.0, patch->get(p)) * 1000.0);
        };
        e->attackTime = ms(idx == 0 ? kEnv1Attack : kEnv2Attack) / 1000.0;
        e->holdTime = ms(idx == 0 ? kEnv1Hold : kEnv2Hold) / 1000.0;
        e->decayTime = ms(idx == 0 ? kEnv1Decay : kEnv2Decay) / 1000.0;
        e->sustainVolume = patch->get(idx == 0 ? kEnv1Sustain : kEnv2Sustain);
        e->releaseTime = ms(idx == 0 ? kEnv1Release : kEnv2Release) / 1000.0;
        e->forceReleaseTime = e->releaseTime;
    };
    setupEnv(env1, 0);
    setupEnv(env2, 1);

    providerA->setMorph(cache.wt[0], cache.wtPos[0]);
    providerB->setMorph(cache.wt[1], cache.wtPos[1]);
}

float SWSVoice::lfoValue(const Note& note, LfoState& st, int idx) const {
    double t = note.passedTime - cache.lfoDelay[idx];
    if (t < 0) {
        st.value = 0.f;
        return 0.f;
    }
    double rate = cache.lfoRate[idx];
    double ph = frac(static_cast<float>(t * rate + cache.lfoPhase[idx]));
    float v;
    switch (cache.lfoShape[idx]) {
        case 0: v = static_cast<float>(std::sin(ph * 6.2831853)); break;
        case 1: v = 1.f - 4.f * std::fabs(static_cast<float>(ph) - 0.5f); break;
        case 2: v = 2.f * static_cast<float>(ph) - 1.f; break;
        case 3: v = ph < 0.5 ? 1.f : -1.f; break;
        case 4: {
            float step = static_cast<float>(std::floor(t * rate));
            if (step != st.lastStep) {
                st.lastStep = step;
                st.rng ^= st.rng << 13;
                st.rng ^= st.rng >> 17;
                st.rng ^= st.rng << 5;
                st.value = static_cast<int32_t>(st.rng) / 2147483648.f;
            }
            return clamp11(st.value);
        }
        case 5: v = std::exp(-3.f * static_cast<float>(frac(t * 0.25))); break;
        default: v = 0.f; break;
    }
    float a = 1.f - 0.6f * cache.lfoSmooth[idx];
    st.value = a * v + (1.f - a) * st.value;
    return clamp11(st.value);
}

float SWSVoice::filterSample(const Note& note, FilterState& st, float input, int idx,
                             float cutoffHz) const {
    float hz = cutoffHz * getData(note)->keytrack[idx];
    hz = std::min(hz, static_cast<float>(sampleRate) * 0.45f);

    float x = input * (1.f + cache.drive[idx] * 9.f);
    x = softTan(x) / std::max(0.1f, softTan(1.f + cache.drive[idx] * 9.f));

    float g = 3.14159265f * hz / static_cast<float>(sampleRate);
    g = std::min(g, 1.3f);
    float g2 = g * g;
    g = g * (1.f + g2 * (0.3333333f + g2 * 0.1333333f));
    float q = 0.6f + cache.reso[idx] * cache.reso[idx] * 22.f;
    if (cache.filterType[idx] == 8) q *= 4.f;
    float k = 1.f / q;
    float a1 = 1.f / (1.f + g * (g + k));
    float a2 = g * a1;
    float a3 = g * a2;

    auto svf = [&](float in, float& ic1, float& ic2, float& lp, float& bp, float& hp) {
        float v3 = in - ic2;
        float v1 = a1 * ic1 + a2 * v3;
        float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * v1 - ic1;
        ic2 = 2.f * v2 - ic2;
        lp = v2;
        bp = v1;
        hp = in - k * v1 - v2;
    };
    float lp, bp, hp;
    svf(x, st.ic1, st.ic2, lp, bp, hp);
    float out = x;
    switch (cache.filterType[idx]) {
        case 0: out = lp; break;
        case 1: { float l, b, h; svf(lp, st.ic1b, st.ic2b, l, b, h); out = l; break; }
        case 2: out = hp; break;
        case 3: { float l, b, h; svf(hp, st.ic1b, st.ic2b, l, b, h); out = h; break; }
        case 4: out = bp; break;
        case 5: { float l, b, h; svf(bp, st.ic1b, st.ic2b, l, b, h); out = b; break; }
        case 6: out = x - k * bp; break;
        case 7: { float l, b, h; svf(x - k * bp, st.ic1b, st.ic2b, l, b, h); out = x - k * b; break; }
        case 8: out = bp * 1.4f; break;
        case 9: {
            u_index d = static_cast<u_index>(std::max(4.f, static_cast<float>(sampleRate) / std::max(20.f, hz)));
            st.comb.ensureCapacity(d + 4);
            float y = x + 0.82f * st.comb.getFromOldest(0);
            st.comb.write(y * 0.7f);
            out = y * 0.5f;
            break;
        }
        case 10: out = x - 2.f * k * bp; break;
        case 11: out = x * 0.7f + lp * 0.3f; break;
        case 12: out = x * 0.7f + hp * 0.3f; break;
        default: out = lp; break;
    }
    return out;
}

float SWSVoice::oscillator(const Note& note, VoiceState& st,
                           const WaveSampler& sampler, int idx,
                           float fmInput, float pitchMod, float wtMod,
                           float warpMod, float levelMod) const {
    if (!cache.oscOn[idx]) return 0.f;
    (void)st;
    float wtPos = clamp01(cache.wtPos[idx] + wtMod);
    // Fast path: shared provider already carries this block's morph position.
    // Modulated path is only taken when a modulation slot targets WT Pos.
    bool modulated = std::fabs(wtMod) > 0.001f;

    int warp = cache.warp[idx];
    float warpAmt = clamp11(cache.warpAmt[idx] + warpMod);
    float mul = cache.pitchMul[idx] * fastPow2(pitchMod);

    Note tmp;  // WaveSampler only reads phaseSynth / velocitySynth
    tmp.velocitySynth = note.velocitySynth;
    float basePhase;
    if (idx == 0 || cache.syncB) {
        basePhase = note.phaseSynth * mul;
    } else {
        st.oscPhaseB = frac(st.oscPhaseB + note.freqSynth * mul / sampleRate);
        basePhase = st.oscPhaseB;
    }

    float sum = 0.f;
    for (int v = 0; v < cache.unison[idx]; v++) {
        float ph = frac(basePhase * cache.unisonRatio[idx][v] +
                        cache.phaseOffset[idx] + cache.unisonPhase[idx][v]);
        float w = ph;
        switch (warp) {
            case 1: w = std::pow(ph, 1.f / (1.f + std::max(0.f, warpAmt) * 3.f)); break;
            case 2: w = std::pow(ph, 1.f + std::max(0.f, warpAmt) * 3.f); break;
            case 3: w = frac(ph * (1.f + std::fabs(warpAmt) * 8.f)); break;
            case 4: w = 1.f - std::fabs(ph * 2.f - 1.f); break;
            case 5: {
                float width = std::max(0.05f, std::min(0.95f, 0.5f + warpAmt * 0.45f));
                w = ph < width ? 0.5f * ph / width
                               : 0.5f + 0.5f * (ph - width) / (1.f - width);
                break;
            }
            case 6: w = frac(ph + fmInput * warpAmt * 0.5f); break;
            case 8: w = frac(ph * (1.f - std::fabs(warpAmt) * 0.8f) + std::fabs(warpAmt) * 0.8f); break;
            case 9: w = std::fabs(ph * 2.f - 1.f); break;
            default: break;
        }
        tmp.phaseSynth = w;
        if (modulated) {
            // Per-voice morph: only the modulated destinations pay this cost.
            sum += WavetableBank::instance().get(cache.wt[idx]).get(w, wtPos) *
                   note.velocitySynth;
        } else {
            sum += sampler.getAmp(tmp);
        }
    }
    sum /= std::sqrt(static_cast<float>(cache.unison[idx]));
    if (warp == 7) sum *= 1.f + warpAmt * std::sin(basePhase * 6.2831853f);
    sum *= clamp01(cache.level[idx] + levelMod);
    return sum;
}

u_sample SWSVoice::getAmp(const Note& note) const {
    VoiceState& st = *getData(note);

    // Framework envelopes supply the per-sample envelope state.
    float env1v = env1->getAmp(note);
    float env2v = env2->getAmp(note);
    float lfo1 = lfoValue(note, st.lfo[0], 0);
    float lfo2 = lfoValue(note, st.lfo[1], 1);

    float src[kModSourceCount] = {};
    src[kSrcVelocity] = note.velocitySynth;
    src[kSrcNote] = (note.id - 60.f) / 64.f + 0.5f;
    src[kSrcAftertouch] = patch->get(kAftertouch);
    src[kSrcModWheel] = std::max(patch->get(kModWheel), note.cfg->Modulation);
    src[kSrcPitchBend] = note.pitchBend * 0.5f + 0.5f;
    src[kSrcMacro1] = patch->get(kMacro1);
    src[kSrcMacro2] = patch->get(kMacro2);
    src[kSrcMacro3] = patch->get(kMacro3);
    src[kSrcMacro4] = patch->get(kMacro4);
    src[kSrcLfo1] = lfo1;
    src[kSrcLfo2] = lfo2;
    src[kSrcEnv1] = env1v;
    src[kSrcEnv2] = env2v;
    src[kSrcNoise] = st.noise;
    src[kSrcConstant] = 1.f;

    float mod[kModDestCount] = {};
    for (int i = 0; i < 16; i++) {
        if (cache.modSrc[i] && cache.modDst[i]) {
            mod[cache.modDst[i]] += cache.modAmt[i] * src[cache.modSrc[i]];
        }
    }

    float oscA = oscillator(note, st, *samplerA, 0, 0.f,
                            mod[kDstOscAPitch] + mod[kDstPitch],
                            mod[kDstOscAWTPos], mod[kDstOscAWarp],
                            mod[kDstOscALevel] + mod[kDstAmp]);
    float oscB = oscillator(note, st, *samplerB, 1, oscA,
                            mod[kDstOscBPitch] + mod[kDstPitch],
                            mod[kDstOscBWTPos], mod[kDstOscBWarp],
                            mod[kDstOscBLevel] + mod[kDstAmp]);

    // Framework noise source (different colours approximated by filtering).
    float noiseOut = noiseSrc->getAmp(note);
    if (cache.noiseType == 1) {
        st.noiseLp += 0.02f * (noiseOut - st.noiseLp);
        st.noiseLp2 += 0.15f * (noiseOut - st.noiseLp2);
        noiseOut = (noiseOut + st.noiseLp + st.noiseLp2) * 0.45f;
    } else if (cache.noiseType == 2) {
        st.noiseLp = clamp11(st.noiseLp + noiseOut * 0.02f);
        noiseOut = st.noiseLp;
    }
    st.noise = noiseOut;
    float mix = (oscA + oscB) * 0.7f;
    if (cache.noiseOn) mix += noiseOut * clamp01(cache.noiseLevel + mod[kDstNoiseLevel]) * 0.7f;

    auto filterStage = [&](int idx, float in, float cutoffMod, float resoMod, float driveMod,
                           float env1Amt, float env2Amt, float lfo1Amt, float velAmt) {
        if (!cache.filterOn[idx]) return in;
        float cutoff = cache.cutoffHz[idx];
        cutoff *= fastPow2((env1Amt * env1v + env2Amt * env2v +
                            lfo1Amt * lfo1 + velAmt * (note.velocitySynth - 0.5f) +
                            cutoffMod) * 2.f);
        (void)resoMod; (void)driveMod;
        return filterSample(note, st.filter[idx], in, idx, cutoff);
    };
    float f1 = filterStage(0, mix, mod[kDstFilter1Cutoff], mod[kDstFilter1Reso],
                           mod[kDstFilter1Drive], cache.env1Amt[0], cache.env2Amt[0],
                           cache.lfo1Amt[0], cache.velAmt[0]);
    float f2 = filterStage(1, mix, mod[kDstFilter2Cutoff], mod[kDstFilter2Reso], 0.f,
                           cache.env1Amt[1], cache.env2Amt[1], cache.lfo1Amt[1], cache.velAmt[1]);
    float filtered = cache.filterRoute == 0 ? f2
                                            : (f1 + f2) * cache.filterMix;
    if (cache.filterRoute == 0 && !cache.filterOn[1]) filtered = f1;
    mix = mix * (1.f - cache.filterMix) + filtered * cache.filterMix;

    float amp = env1v * cache.volume * cache.expression * (1.f + mod[kDstAmp] * 0.5f);
    return static_cast<u_sample>(mix * std::max(0.f, amp));
}

bool SWSVoice::noMoreData(const Note& note) const {
    if (!env1->noMoreData(note)) return false;
    if (cache.filterOn[1] && !env2->noMoreData(note)) return false;
    return true;
}

yzrilyzr_simplesynth::NoteProcPtr SWSVoice::clone() const {
    return mksp<SWSVoice>(patch);
}

yzrilyzr_lang::String SWSVoice::toString() const { return "SWSVoice"; }

//------------------------------------------------------------------------
// Effects - SimpleDSP modules driven once per block
//------------------------------------------------------------------------
void SWSVoice::configureFx() {
    auto setChorus = [&](const u_sp<Chorus>& c, float rate, float depth) {
        setOscFreq(c->osc, rate);
        c->depthMs = depth;
    };
    float hyperSize = patch->get(kFx1Size);
    setChorus(hyperA, 0.12f + hyperSize * 0.5f, 2.f + hyperSize * 8.f);
    setChorus(hyperB, 0.19f + hyperSize * 0.7f, 3.f + hyperSize * 11.f);
    setChorus(chorus, patch->mapExp(kFx5Rate, 0.05f, 12.f),
              patch->map(kFx5Depth, 0.5f, 14.f));
    setOscFreq(phaser->osc, patch->mapExp(kFx4Rate, 0.05f, 12.f));
    phaser->depthMs = patch->map(kFx4Depth, 0.2f, 6.f);
    phaser->stages = 2 + static_cast<uint32_t>(patch->get(kFx4Stages) * 10.f);
    flanger->delayTimeMs = patch->map(kFx3Depth, 0.4f, 8.f);
    flanger->feedback = patch->bipolar(kFx3Feedback) * 0.85f;
    delay->delayTimeMs = patch->mapExp(kFx6Time, 20.f, 1200.f);
    delay->feedback = patch->get(kFx6Feedback) * 0.92f;
    reverb->roomSize = patch->get(kFx7Size);
    reverb->damper = patch->get(kFx7Damp);

    float eqFreq[3] = {patch->mapExp(kFx9Low, 60.f, 400.f),
                       patch->mapExp(kFx9Mid, 300.f, 3000.f),
                       patch->mapExp(kFx9High, 2000.f, 12000.f)};
    BiquadIIR* eqs[3] = {eqLow.get(), eqMid.get(), eqHigh.get()};
    int eqTypes[3] = {LOWSHELF, BELL, HIGHSHELF};
    for (int i = 0; i < 3; i++) {
        eqs[i]->type = eqTypes[i];
        eqs[i]->freq = eqFreq[i];
        eqs[i]->q = 0.7f;
        eqs[i]->gain = patch->bipolar(static_cast<SWSParam>(kFx9Low + i)) * 12.f;
    }
    outFilter->type = LOWPASS;
    outFilter->freq = patch->mapExp(kFx10Cutoff, 200.f, 18000.f);
    outFilter->q = 0.5f + patch->get(kFx10Reso) * 8.f;

    float sig = patch->get(kFx1Size) * 1.1f + patch->get(kFx3Depth) * 1.7f +
                patch->get(kFx4Depth) * 1.3f + patch->get(kFx4Stages) * 1.9f +
                patch->get(kFx5Depth) * 2.1f + patch->get(kFx6Time) * 2.3f +
                patch->get(kFx7Size) * 2.7f + patch->get(kFx9Low) * 3.1f +
                patch->get(kFx9Mid) * 3.3f + patch->get(kFx9High) * 3.7f +
                patch->get(kFx10Cutoff) * 4.1f + static_cast<float>(sampleRate) * 0.0001f;
    if (sig != lastFxSig) {
        hyperA->init(sampleRate);
        hyperB->init(sampleRate);
        chorus->init(sampleRate);
        phaser->init(sampleRate);
        flanger->init(sampleRate);
        delay->init(sampleRate);
        reverb->init(sampleRate);
        eqLow->init(sampleRate);
        eqMid->init(sampleRate);
        eqHigh->init(sampleRate);
        outFilter->init(sampleRate);
        lastFxSig = sig;
    }
    hyperA->wetRatio = hyperB->wetRatio = patch->get(kFx1Mix);
    chorus->wetRatio = patch->get(kFx5Mix);
    phaser->wetRatio = patch->get(kFx4Mix);
    flanger->wetRatio = patch->get(kFx3Mix);
    delay->wetRatio = patch->get(kFx6Mix);
    reverb->wetRatio = patch->get(kFx7Mix);
}

void SWSVoice::postProcess(u_sample* input, u_index length) {
    updateCache();
    configureFx();
    if (input == nullptr || length <= 0) return;

    if (patch->get(kFx1On) > 0.5f) {
        float mixv = patch->get(kFx1Mix);
        for (u_index i = 0; i < length; i++) {
            float x = input[i];
            input[i] = x * (1.f - mixv) + (hyperA->procDsp(x) + hyperB->procDsp(x)) * 0.5f * mixv;
        }
    }
    if (patch->get(kFx2On) > 0.5f) {
        float drive = patch->get(kFx2Drive);
        float mixv = patch->get(kFx2Mix);
        float gain = 1.f + drive * 24.f;
        float norm = std::max(0.1f, softTan(gain));
        for (u_index i = 0; i < length; i++) {
            float x = input[i];
            float y = softTan(x * gain) / norm;
            input[i] = x * (1.f - mixv) + y * mixv;
        }
    }
    if (patch->get(kFx3On) > 0.5f) flanger->procBlock(input, length);
    if (patch->get(kFx4On) > 0.5f) phaser->procBlock(input, length);
    if (patch->get(kFx5On) > 0.5f) chorus->procBlock(input, length);
    if (patch->get(kFx6On) > 0.5f) delay->procBlock(input, length);
    if (patch->get(kFx7On) > 0.5f) reverb->procBlock(input, input, length);
    if (patch->get(kFx8On) > 0.5f) {
        float threshold = patch->map(kFx8Threshold, 0.05f, 1.f);
        float ratio = patch->map(kFx8Ratio, 1.f, 20.f);
        float mixv = patch->get(kFx8Mix);
        for (u_index i = 0; i < length; i++) {
            float x = input[i];
            float a = std::fabs(x);
            compEnv += (a > compEnv ? 0.02f : 0.002f) * (a - compEnv);
            float g = compEnv > threshold ? std::pow(threshold / compEnv, 1.f - 1.f / ratio) : 1.f;
            input[i] = x * (1.f - mixv + mixv * g);
        }
    }
    if (patch->get(kFx9On) > 0.5f) {
        eqLow->procBlock(input, length);
        eqMid->procBlock(input, length);
        eqHigh->procBlock(input, length);
    }
    if (patch->get(kFx10On) > 0.5f) outFilter->procBlock(input, length);
    if (patch->get(kLimiter) > 0.5f) {
        float norm = softTan(1.2f);
        for (u_index i = 0; i < length; i++) input[i] = softTan(input[i] * 1.2f) / norm;
    }
}

}  // namespace SWS
