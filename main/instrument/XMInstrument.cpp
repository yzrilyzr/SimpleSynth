#include "XMInstrument.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "array/Array.hpp"
#include "events/ChannelConfig.h"
#include "events/ChannelEvent.h"
#include "events/NoteUpdater.h"
#include "synth/enveloper/AHDSREnvelop.h"
#include "synth/enveloper/FadeOutEnvelop.h"
#include "synth/enveloper/GraphEnvelop.h"
#include "synth/util/AmplitudeSources.h"
#include "synth/util/EnvUtil.h"
#include "util/MIDIFile.h"

using namespace yzrilyzr_array;
using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
namespace {
double xmTicksPerSecond(short bpm) {
    double tps = static_cast<double>(bpm) * 0.4;
    return (std::isfinite(tps) && tps > 0.0) ? tps : 50.0;
}
double clampFinite(double v, double lo, double hi) {
    if (!std::isfinite(v)) return 0.0;
    return std::max(lo, std::min(hi, v));
}
}  // namespace
XMInstrument::XMInstrument(u_sp<XMFile::Module> mod) : mod(mod) {
    for (u_index i = 0; i < mod->instruments.size(); i++) {
        insts.add(mksp<XMNoteProcessor>(mod, &mod->instruments[i], i));
    }
}

XMNoteProcessor::XMNoteProcessor(u_sp<XMFile::Module> mod, XMFile::Instrument *instrument, int ii) : mod(mod), xmInstrument(instrument), instrumentInModIndex(ii) {
    samples.reserve(instrument->num_samples);
    const double tps = xmTicksPerSecond(mod->bpm);

    auto buildEnvelope = [&](XMFile::Envelop &env, bool isPan) -> u_sp<GraphEnvelop> {
        int n = std::min<int>(env.num_points, static_cast<int>(env.points.size()));
        if (!env.enabled || n <= 0) return nullptr;
        DoubleArray pts(n * 2);
        int lastFrame = 0;
        for (int i = 0; i < n; i++) {
            XMFile::EnvelopPoint &envelopPoint = env.points[i];
            int frame = std::max(0, envelopPoint.frame);
            if (i > 0 && frame <= lastFrame) frame = lastFrame + 1;
            lastFrame = frame;
            pts[i * 2] = static_cast<u_time>(frame) * 1000.0 / tps;
            if (isPan) {
                double v = (std::clamp(envelopPoint.value, 0, 64) - 32) / 32.0;
                pts[i * 2 + 1] = std::clamp(v, -1.0, 1.0);
            } else {
                double v = std::clamp(envelopPoint.value, 0, 64) / 64.0;
                pts[i * 2 + 1] = std::clamp(v, 0.0, 1.0);
            }
        }
        int sustain = env.sustain_enabled ? std::clamp(env.sustain_point, 0, n - 1) : -1;
        int loopStart = env.loop_enabled ? std::clamp(env.loop_start_point, 0, n - 1) : -1;
        int loopEnd = env.loop_enabled ? std::clamp(env.loop_end_point, 0, n - 1) : -1;
        if (loopStart >= 0 && loopEnd <= loopStart) {
            loopStart = -1;
            loopEnd = -1;
        }
        if (sustain >= 0 && loopStart >= 0 && sustain >= loopEnd) {
            // A sustain point after the loop range is ignored; a sustain point
            // inside the loop is valid and handled by GraphEnvelop.
            sustain = -1;
        }
        return mksp<GraphEnvelop>(sustain, loopStart, loopEnd, pts);
    };

    XMFile::Envelop &volEnv = xmInstrument->volume_envelope;
    volEnvelop = buildEnvelope(volEnv, false);
    if (volEnvelop != nullptr) {
        // OpenMPT/FT2 fadeout: per tick nFadeOutVol (16.16) -= fadeout * 2,
        // volume = volume * nFadeOutVol / 65536. Convert to a per-second rate.
        float fade = std::isfinite(static_cast<float>(xmInstrument->volume_fadeout))
                         ? static_cast<float>(xmInstrument->volume_fadeout) * 2.0f * static_cast<float>(tps) / 65536.0f
                         : 0.0f;
        if (fade < 0.0f) fade = 0.0f;
        fadeoutEnvelop = mksp<FadeOutEnvelop>(fade, FadeOutEnvelop::OnNoteOff);
    } else {
        volEnvelop = mksp<AHDSREnvelop>(0, 1, 1, 1, 1, true, 100, 50, Pow(-5), Pow(5), Pow(5));
    }
    XMFile::Envelop &panEnv = xmInstrument->panning_envelope;
    panEnvelop = buildEnvelope(panEnv, true);

    int numSamples = std::min<int>(instrument->num_samples, static_cast<int>(instrument->samples.size()));
    for (int i = 0; i < numSamples; i++) {
        XMFile::SampleData &xsample = xmInstrument->samples[i];
        double noteOffset = static_cast<double>(xsample.relative_note) + static_cast<double>(xsample.finetune) / 128.0 + 12.0;
        noteOffset = std::clamp(noteOffset, -96.0, 96.0);
        double loopFreq = (1.0 / 32.0) * std::pow(2.0, -noteOffset / 12.0);
        if (!std::isfinite(loopFreq) || loopFreq <= 0.0) loopFreq = 1.0 / 32.0;

        u_index dataLen = (xsample.bits == 16) ? static_cast<u_index>(xsample.data16.length)
                                               : static_cast<u_index>(xsample.data8.length);
        if (dataLen < 0) dataLen = 0;
        int32_t loopStart = std::clamp<int32_t>(xsample.loop_start, 0, static_cast<int32_t>(std::min<u_index>(dataLen, 0x7FFFFFFF)));
        int32_t loopEnd = std::clamp<int32_t>(xsample.loop_end, 0, static_cast<int32_t>(std::min<u_index>(dataLen, 0x7FFFFFFF)));
        int loopType = getLoopType(xsample.loop_type);
        if (loopEnd <= loopStart) loopType = WaveSampler::LOOP_DISABLE;

        WaveSamplerBuilder builder;
        builder.sampleFreq(loopFreq, 1).loop(loopStart, loopEnd, loopType);
        if (xsample.bits == 8 && xsample.data8.length > 0)
            builder.sample(xsample.data8);
        else if (xsample.bits == 16 && xsample.data16.length > 0)
            builder.sample(xsample.data16);
        double volume = std::clamp(static_cast<double>(xsample.volume), 0.0, 1.0);
        u_sp<NoteProcessor> sample = builder.build() * volume;
        samples.emplace_back(sample);
    }
}
void XMNoteProcessor::init(ChannelConfig &cfg) {
    volEnvelop->init(cfg);
    if (fadeoutEnvelop != nullptr) fadeoutEnvelop->init(cfg);
    if (panEnvelop != nullptr) panEnvelop->init(cfg);
}
u_sample XMNoteProcessor::getAmp(const Note &note) const {
    if (samples.size() == 0 || xmInstrument == nullptr) return 0;
    u_time deltaTime = note.cfg->deltaTime;
    if (!std::isfinite(deltaTime) || deltaTime < 0) deltaTime = 0;
    const double tps = xmTicksPerSecond(mod->bpm);

    // 根据音符id获取采样索引
    if (note.id < 0 || static_cast<u_index>(note.id) >= xmInstrument->sample_of_notes.length) return 0;
    int sampleIndex = (xmInstrument->sample_of_notes)[note.id];
    if (sampleIndex < 0 || static_cast<size_t>(sampleIndex) >= samples.size() || samples[sampleIndex] == nullptr) return 0;
    // 计算效果
    Note &n = const_cast<Note &>(note);
    if (currentVolCol > 0) {
        if (currentVolCol >= 0x10 && currentVolCol <= 0x50) {
            n.velocity = static_cast<s_note_vel>(Math::sqrt(Util::clamp01((float)(currentVolCol - 0x10) / 0x40)));
        } else {
            switch (currentVolCol >> 4) {
                // Raw XM volume column: 6x = slide down, 7x = slide up.
                case 0x6:
                case XMFile::VolumeColumn::VOLUME_SLIDE_DOWN: {
                    n.velocity -= static_cast<s_note_vel>((float)(currentVolCol & 0xf) * 0.5 / 0xf);
                    n.velocity = static_cast<s_note_vel>(Util::clamp01(n.velocity));
                    currentVolCol = 0;
                } break;
                case 0x7:
                case XMFile::VolumeColumn::VOLUME_SLIDE_UP: {
                    n.velocity += static_cast<s_note_vel>((float)(currentVolCol & 0xf) * 0.5 / 0xf);
                    n.velocity = static_cast<s_note_vel>(Util::clamp01(n.velocity));
                    currentVolCol = 0;
                } break;
            }
        }
        // 重置
    }

    // XM tone portamento is available both as effect 3xx and as volume column Fx.
    // A parameter of 0 reuses the last non-zero speed (XM effect memory).
    bool doTonePortamento = (currentEffect == XMFile::EffectType::TONE_PORTAMENTO);
    int tonePortamentoParam = effectArg;
    if ((currentVolCol >> 4) == 0xF) {
        doTonePortamento = true;
        tonePortamentoParam = currentVolCol & 0xF;
    }
    if (doTonePortamento) {
        if (tonePortamentoParam > 0)
            tonePortamentoSpeed = tonePortamentoParam;
        else
            tonePortamentoParam = tonePortamentoSpeed;
        if (n.dataInvalidated) {
            s_note_id sourceNote = (previousTriggeredNote >= 0) ? previousTriggeredNote : n.lastPortamentoID;
            portamentoIDDelta = sourceNote - n.id;
        }
        if (tonePortamentoParam > 0) {
            double slidePerTick = tonePortamentoParam / 16.0;
            double slidePerSec = slidePerTick * tps;
            double step = slidePerSec * deltaTime;
            if (portamentoIDDelta > 0) {
                portamentoIDDelta -= step;
                if (portamentoIDDelta < 0) portamentoIDDelta = 0;
            } else if (portamentoIDDelta < 0) {
                portamentoIDDelta += step;
                if (portamentoIDDelta > 0) portamentoIDDelta = 0;
            }
            portamentoIDDelta = std::clamp(portamentoIDDelta, -120.0, 120.0);
        }
    }

    if (currentEffect != 0 || effectArg != 0) {
        switch (currentEffect) {
            case XMFile::EffectType::SET_VOLUME: {
                int vol = std::clamp(effectArg, 0, 127);
                n.velocity = static_cast<s_note_vel>(Math::sqrt((float)vol / 127.0f));
            } break;
            case XMFile::EffectType::ARPEGGIO:  // 琶音
            {
                int tick = static_cast<int>(note.passedTime * tps);
                if (tick < 0) tick = 0;
                int whichNote = tick % 3;
                if (whichNote == 0)
                    arpeggioIDDelta = 0;
                else if (whichNote == 1)
                    arpeggioIDDelta = (effectArg >> 4) & 0xf;
                else if (whichNote == 2)
                    arpeggioIDDelta = effectArg & 0xf;
            } break;
            case XMFile::EffectType::VOLUME_SLIDE:  // 指定速率音量滑动
            {
                int x = (effectArg >> 4) & 0xf;
                int y = effectArg & 0xf;
                if (y != 0) {
                    n.velocity -= (u_sample)y * deltaTime * tps * (0.4 / 64);
                } else if (x != 0) {
                    n.velocity += (u_sample)x * deltaTime * tps * (0.4 / 64);
                }
                n.velocity = static_cast<s_note_vel>(Util::clamp01(n.velocity));
            } break;
            case XMFile::EffectType::PORTAMENTO_UP:  // 指定速率上升音高
            {
                portamentoIDDelta += (s_note_vel)effectArg / 16.0 * tps * deltaTime;
                portamentoIDDelta = std::clamp(portamentoIDDelta, -120.0, 120.0);
            } break;
            case XMFile::EffectType::PORTAMENTO_DOWN:  // 指定速率下滑音高
            {
                portamentoIDDelta -= (s_note_vel)effectArg / 16.0 * tps * deltaTime;
                portamentoIDDelta = std::clamp(portamentoIDDelta, -120.0, 120.0);
            } break;
            case XMFile::EffectType::TONE_PORTAMENTO:  // handled above (effect 3xx / volume column Fx)
                break;
            case XMFile::EffectType::EXTENDED_TYPE: {
                switch (effectArg >> 4) {
                    case 9:  // 重触发
                    {
                        int param = effectArg & 0xf;
                        if (param > 0) {
                            float val = (float)param / (float)tps;
                            if (n.passedTime > val) {
                                NoteUpdater::noteOn(n, *n.cfg, n.id, 1);
                            }
                        }
                    } break;
                }
            } break;
        }
    }
    n.pitchBend = static_cast<float>(std::clamp(portamentoIDDelta + static_cast<double>(arpeggioIDDelta), -120.0, 120.0));
    // 生成采样数据
    double sampleData = samples[sampleIndex]->getAmp(note);
    if (!std::isfinite(sampleData)) sampleData = 0;
    // 生成音量包络
    double volEnv = volEnvelop ? volEnvelop->getAmp(note) : 1.0;
    if (!std::isfinite(volEnv)) volEnv = 0;
    if (fadeoutEnvelop != nullptr) {
        double fade = fadeoutEnvelop->getAmp(note);
        if (!std::isfinite(fade)) fade = 0;
        volEnv *= fade;
    }
    // 执行Pan设置
    if (panEnvelop != nullptr) {
        double panEnv = panEnvelop->getAmp(note);
        if (!std::isfinite(panEnv)) panEnv = 0;
        note.cfg->Pan = static_cast<decltype(note.cfg->Pan)>(std::clamp(panEnv, -1.0, 1.0));
    }
    double amp = volEnv * sampleData;
    if (!std::isfinite(amp)) return 0;
    return amp;
}
void XMNoteProcessor::cc(ChannelConfig &cfg, ChannelControl &cc) {
    if (cc.control == 256) {
        uint32_t v = cc.value;
        currentVolCol = (v >> 16) & 0xff;
        currentEffect = (v >> 8) & 0xff;
        effectArg = v & 0xff;
        cfg.Pan = 0;
        if (currentVolCol >> 4 == 0xc) {
            int p = (currentVolCol & 0xf) - 8;
            if (p == 0)
                cfg.Pan = 0;
            else if (p < 0)
                cfg.Pan = (float)p / 8;
            else
                cfg.Pan = (float)p / 7;
        }
        if (currentEffect == XMFile::EffectType::SET_PANNING) {
            int p = std::clamp(effectArg, 0, 255) - 128;
            cfg.Pan = (float)p / 128.0f;
        }
        cfg.Pan = static_cast<decltype(cfg.Pan)>(std::clamp<float>(cfg.Pan, -1.0f, 1.0f));
        // Tell the mixer that the next note should be treated as a legato /
        // portamento target instead of starting a new voice.
        cfg.Legato = (currentEffect == XMFile::EffectType::TONE_PORTAMENTO) || ((currentVolCol >> 4) == 0xF);
    }
}
void XMNoteProcessor::noteOn(ChannelConfig &cfg, s_note_id id, s_note_vel vel) {
    previousTriggeredNote = lastTriggeredNote;
    lastTriggeredNote = id;
    portamentoIDDelta = 0;
    arpeggioIDDelta = 0;
}

int XMNoteProcessor::getLoopType(XMFile::Loop loop_type) {
    switch (loop_type) {
        case XMFile::Loop::XM_NO_LOOP:
            return WaveSampler::LOOP_DISABLE;
        case XMFile::Loop::XM_FORWARD_LOOP:
            return WaveSampler::LOOP_LOOP;
        case XMFile::Loop::XM_PING_PONG_LOOP:
            return WaveSampler::LOOP_PING_PONG;
        default:
            return WaveSampler::LOOP_DISABLE;
    }
}
bool XMNoteProcessor::noMoreData(const Note &note) const {
    if (note.fclosed(*note.cfg)) return true;
    // A real XM volume envelope reaching its last point does NOT end the note.
    // In XM (see libxm's xm_envelope_tick), the envelope just holds its final
    // value; a channel ends only when its sample finishes (non-looping) or when
    // the note is released and fadeout reaches zero. GraphEnvelop marks the
    // envelope as finished at the last point, but using that here would kill
    // the instrument far too early (e.g. ~0.5s for short envelopes), which is
    // the reported "envelope exits early / instrument too short" bug.
    const bool hasXMVolumeEnv = xmInstrument != nullptr &&
                                xmInstrument->volume_envelope.enabled &&
                                xmInstrument->volume_envelope.num_points > 0;
    if (hasXMVolumeEnv) {
        // Note released: let the XM fadeout decide when the voice is done.
        if (fadeoutEnvelop != nullptr && fadeoutEnvelop->noMoreData(note)) return true;
        // A non-looping sample finishing must not cut off an active XM fadeout:
        // in libxm the channel keeps ticking its fadeout until it reaches zero.
        const bool hasFadeout = xmInstrument->volume_fadeout > 0;
        if (hasFadeout && note.closed(*note.cfg)) return false;
        // Non-looping sample fully played -> nothing left to output.
        if (note.id >= 0 && static_cast<u_index>(note.id) < xmInstrument->sample_of_notes.length) {
            int sampleIndex = xmInstrument->sample_of_notes[note.id];
            if (sampleIndex >= 0 && static_cast<size_t>(sampleIndex) < samples.size() &&
                samples[sampleIndex] != nullptr && samples[sampleIndex]->noMoreData(note)) {
                return true;
            }
        }
        return false;
    }
    // No XM volume envelope: the fallback AHDSR envelope owns the lifetime.
    if (volEnvelop != nullptr && volEnvelop->noMoreData(note)) return true;
    if (fadeoutEnvelop != nullptr) return fadeoutEnvelop->noMoreData(note);
    return false;
}
NoteProcPtr XMNoteProcessor::clone() const {
    auto p = mksp<XMNoteProcessor>();
    p->xmInstrument = xmInstrument;
    p->samples = samples;
    p->volEnvelop = volEnvelop ? volEnvelop->clone() : nullptr;
    p->panEnvelop = panEnvelop ? panEnvelop->clone() : nullptr;
    p->fadeoutEnvelop = fadeoutEnvelop ? fadeoutEnvelop->clone() : nullptr;
    p->instrumentInModIndex = instrumentInModIndex;
    p->mod = mod;
    p->currentEffect = currentEffect;
    p->effectArg = effectArg;
    p->currentVolCol = currentVolCol;
    p->tonePortamentoSpeed = tonePortamentoSpeed;
    p->lastTriggeredNote = lastTriggeredNote;
    p->previousTriggeredNote = previousTriggeredNote;
    p->portamentoIDDelta = portamentoIDDelta;
    p->arpeggioIDDelta = arpeggioIDDelta;
    return p;
}
