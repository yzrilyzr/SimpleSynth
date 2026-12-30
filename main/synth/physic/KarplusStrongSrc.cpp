#include "KarplusStrongSrc.h"

#include "dsp/BufferDelayer.h"
#include "dsp/DSP.h"
#include "dsp/InterpolateFunction.h"
#include "events/NoteUpdater.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
void KarplusStrongSrc::onRegisterParam() {
    RegisterUtil::registerParamNormal01(*this, "Alpha", &alpha);
    RegisterUtil::registerParamSrc(*this, "Burst", &burst);
    RegisterUtil::registerParamSampleData(*this, "BurstSample", &burstSampleData);
    registerParamInterpolator("AlphaInterpolator", &alphaInterpolator);
}
KarplusStrongSrc::KarplusStrongSrc() {}
KarplusStrongSrcKeyData* KarplusStrongSrc::init(KarplusStrongSrcKeyData* data, const Note& note) const {
    if (data == nullptr) {
        data = new KarplusStrongSrcKeyData();
    }
    if (alphaInterpolator != nullptr) {
        data->alpha = alphaInterpolator->y(note.id);
    } else {
        data->alpha = alpha;
    }
    RingBufferSample& buffer = data->buffer;
    buffer.reset();
    buffer.fill(0);
    u_freq freq = getInitSetFreq(note);
    u_sample bufferLength = note.cfg->sampleRate / freq;
    u_index lengthInt = (u_index)ceil(bufferLength) + 3;
    buffer.ensureCapacity(bufferLength);
    static thread_local FixedRandom random;
    if (burstSampleData != nullptr) {
        auto& data = *burstSampleData;
        u_sample dataLen = data.length;
        for (u_index i = 0; i < lengthInt; i++) {
            u_sample dIndex = (u_sample)i * dataLen / bufferLength;
            int32_t iIndex = (int32_t)dIndex;
            u_phase y0 = data[RingBufferUtil::mod(iIndex - 1, dataLen)];
            u_phase y1 = data[RingBufferUtil::mod(iIndex, dataLen)];
            u_phase y2 = data[RingBufferUtil::mod(iIndex + 1, dataLen)];
            u_phase y3 = data[RingBufferUtil::mod(iIndex + 2, dataLen)];
            u_sample val = InterpolateFunction::cubicSpline(dIndex, iIndex, y0, y1, y2, y3);
            buffer.write(val * note.velocitySynth);
        }
    } else if (burst != nullptr) {
        Note initNote(note.uniqueID);
        initNote.set(note);
        ChannelConfig& cfg = *note.cfg;
        u_time cur = cfg.currentTime;
        u_time dt = cfg.deltaTime;
        NoteProcessor& pro = *burst;
        for (u_index i = 0; i < lengthInt; i++) {
            NoteUpdater::preUpdateNote(initNote, cfg);
            buffer.write(pro.getAmp(initNote));
            NoteUpdater::postUpdateNote(initNote, cfg);
            cfg.currentTime += dt;
        }
        cfg.currentTime = cur;
    } else {
        for (u_index i = 0; i < lengthInt; i++) {
            buffer.write(random.next() * note.velocitySynth);
        }
    }
    return data;
}
u_freq KarplusStrongSrc::getInitSetFreq(const Note& note) const {
    u_freq freq2 = constFreq;
    if (freq2 == 0) freq2 = note.freqSynth;
    return freq2;
}
void KarplusStrongSrc::init(ChannelConfig& cfg) {
    if (burst != nullptr) burst->init(cfg);
}
NoteProcPtr KarplusStrongSrc::clone() const { return KarplusStrongBuilder().alpha(alpha).alpha(alphaInterpolator).burst(burstSampleData).burst(burst).constFreq(constFreq).build(); }
u_sample KarplusStrongSrc::getAmp(const Note& note) const {
    KarplusStrongSrcKeyData& data = *getData(note);
    RingBufferSample& buffer = data.buffer;
    u_freq freq2 = getSetFreq(note);
    u_sample len = RingBufferUtil::freq2delayIndex(freq2, note.cfg->sampleRate);
    buffer.ensureCapacity(len);
    u_sample delayed = BufferDelayer::cubicSplineDelay(buffer, len);
    u_sample newest = buffer.newest();
    u_sample alpha2 = pow(data.alpha, Util::clamp(len, static_cast<u_sample>(0.0), static_cast<u_sample>(800.0)) / 367.0);
    u_sample sum = newest * (1 - alpha2) + delayed * alpha2;
    buffer.write(sum);
    return sum;
}
u_freq KarplusStrongSrc::getSetFreq(const Note& note) const { return constFreq == 0 ? note.freqSynth : constFreq; }
String KarplusStrongSrc::toString() const { return StringFormat::object2string("KarplusStrong", alpha, alphaInterpolator, burstSampleData, burst, constFreq); }
void KarplusStrongSrc::visitNode(ClassRegister* parent, const NodeVisitor<ClassRegister*>& v) {
    if (v(parent, this)) {
        if (burst != nullptr) burst->visitNode(this, v);
        if (alphaInterpolator != nullptr) alphaInterpolator->visitNode(this, v);
    }
}