#include "SF2FormatInstrument.h"

#include "collection/HashMap.hpp"
#include "dsp/PCM.h"
#include "instrument/SimpleWaveTable.h"
#include "lang/Boxing.h"
#include "lang/System.h"
#include "synth/operator/AmpAdder.h"
#include "synth/osc/sampler/WaveSampler.h"
#include "synth/util/AmpBuilder.h"
#include "synth/util/EnvUtil.h"
#include "util/Util.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_collection;
using namespace yzrilyzr_io;
using namespace yzrilyzr_soundbank;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_array;

using namespace yzrilyzr_simplesynth;
void SF2ExclusiveRegionAmp::put(uint8_t noteS, uint8_t noteE, uint8_t velS, uint8_t velE, NoteProcPtr proc, uint8_t cls) {
    if (cls != 0) {
        for (u_index id = noteS; id <= noteE; id++) exclusiveClass[id] = cls;
    }
    RegionAmp::put(noteS, noteE, velS, velE, proc);
}
void SF2ExclusiveRegionAmp::init(ChannelConfig& cfg) {
    RegionAmp::init(cfg);
    // 通道获取音色时（init 紧随 get 之后被 Mixer 调用）把独占类写入 cfg
    for (int i = 0; i < CHANNEL_MAX_NOTE_ID; i++) {
        if (exclusiveClass[i] != 0) cfg.exclusiveClass[i] = exclusiveClass[i];
    }
}
NonInterpolateAmpSet& SF2ExclusiveDrumSet::add(int note, NoteProcPtr noteProcessor, uint8_t cls) {
    if (cls != 0) exclusiveClass[note] = cls;
    return NonInterpolateAmpSet::add(note, noteProcessor);
}
void SF2ExclusiveDrumSet::init(ChannelConfig& cfg) {
    NonInterpolateAmpSet::init(cfg);
    for (int i = 0; i < CHANNEL_MAX_NOTE_ID; i++) {
        if (exclusiveClass[i] != 0) cfg.exclusiveClass[i] = exclusiveClass[i];
    }
}
double SF2FormatInstrument::time(double in) { return Util::clamp(pow(2, in / 1200.0) * 1000.0, 1.0, 100000.0); }
int32_t SF2FormatInstrument::getGeneratorValue(int id, SF2LayerRegion& lregion, SF2InstrumentRegion& instRegion, SF2Layer& layer, SF2Instrument& in) {
    auto g1 = lregion.getGenerators();
    auto res = g1->get(id);
    if (res.has_value()) return res.value();
    //
    g1 = instRegion.getGenerators();
    res = g1->get(id);
    if (res.has_value()) return res.value();
    //
    auto region1 = layer.getGlobalRegion();
    if (region1 != nullptr) {
        g1 = region1->getGenerators();
        res = g1->get(id);
        if (res.has_value()) return res.value();
    }
    region1 = in.getGlobalRegion();
    //
    if (region1 != nullptr) {
        g1 = region1->getGenerators();
        res = g1->get(id);
        if (res.has_value()) return res.value();
    }
    return NOT_FOUND;
}
int32_t SF2FormatInstrument::getGeneratorValue(int32_t id, u_sp<HashMap<int32_t, int16_t>> g1) {
    auto res = g1->get(id);
    if (res.has_value()) return res.value();
    return NOT_FOUND;
}
SF2FormatInstrument::~SF2FormatInstrument() {}
SF2FormatInstrument::SF2FormatInstrument(InputStream& inputStream) {
    sbx = mksp<SF2Soundbank>(inputStream);
    inputStream.close();
    for (auto& in : sbx->instruments) {
        if (in->getBank() == 128)
            putDrumSet(*in);
        else
            putInst(*in);
    }
    sbx = nullptr;
}
NoteProcPtr SF2FormatInstrument::get(s_bank_id bank, s_program_id program, u_sample_rate sampleRate) {
    auto it = programMap.find({bank, program});
    if (it != programMap.end()) {
        NoteProcPtr p = it->second;
        if (p != nullptr) return p;
    }
    it = programMap.find({0, program});
    if (it != programMap.end()) {
        NoteProcPtr p = it->second;
        if (p != nullptr) return p;
    }
    return nullptr;
}

NoteProcPtr SF2FormatInstrument::getDrumSet(s_bank_id bank, u_sample_rate sampleRate) {
    auto it = drumSetMap.find(bank);
    if (it != drumSetMap.end()) {
        NoteProcPtr p = it->second;
        if (p != nullptr) return p;
    }
    it = drumSetMap.find(0);
    if (it != drumSetMap.end()) {
        NoteProcPtr p = it->second;
        if (p != nullptr) return p;
    }
    return nullptr;
}
void SF2FormatInstrument::putInst(SF2Instrument& instr) {
    u_sp<SF2ExclusiveRegionAmp> src1 = mksp<SF2ExclusiveRegionAmp>();
    programMap[{instr.getBank(), instr.getPreset()}] = src1;
    for (u_sp<SF2InstrumentRegion> instrumentRegion : instr.getRegions()) {
        SF2Layer* layer = instrumentRegion->getLayer();
        for (u_sp<SF2LayerRegion> r1 : layer->getRegions()) {
            putLayerRegion(*src1, instr, *instrumentRegion, *r1, *layer);
        }
    }
    src1->build();
}
void SF2FormatInstrument::putDrumSet(SF2Instrument& instr) {
    auto drums = mksp<SF2ExclusiveDrumSet>();
    drumSetMap[instr.getPreset()] = drums;
    EqualTemperament tuning;
    for (u_sp<SF2InstrumentRegion> instrumentRegion : instr.getRegions()) {
        SF2Layer* layer = instrumentRegion->getLayer();
        for (u_sp<SF2LayerRegion> r1 : layer->getRegions()) {
            SF2Sample* sample = r1->getSample();
            int type = sample->getSampleType();
            uint8_t op = 0;
            ModelByteBuffer* db = sample->getDataBuffer();
            auto sho = r1->getGenerators()->get(43);  // L H键
            if (sho.has_value()) {
                op = sho.value() & 0xff;
            }
            if (op == 0) {
                sho = r1->getGenerators()->get(58);  // 根音
                if (sho.has_value()) op = sho.value();
            }
            if (op == 0) continue;
            // 鼓组也按 SF2 规范应用音量包络与独占类（没写 generator 时按默认值，听感不变）
            SF2VolumeEnvelope volEnv = getVolumeEnvelope(*r1, *instrumentRegion, *layer, instr);
            int32_t exclusiveClass = getGeneratorValue(SF2Region::GENERATOR_EXCLUSIVECLASS, *r1, *instrumentRegion, *layer, instr);
            if (exclusiveClass == NOT_FOUND || exclusiveClass < 0) exclusiveClass = 0;
            NoteProcPtr np =
                AmpBuilder()
                    .src(WaveSamplerBuilder().sampleFreq(tuning.getFrequencyByID(op), (u_sample_rate)sample->getSampleRate()).sample(getSampleProvider(*db)).build())
                    .DAHDSR(volEnv.delayMs, volEnv.attackMs, volEnv.holdMs, volEnv.decayMs, volEnv.sustainLevel, volEnv.canSustain, volEnv.releaseMs, EnvUtil::Line(), EnvUtil::Line(), EnvUtil::Line())
                    .build();
            drums->add(op, np, (uint8_t)exclusiveClass);
        }
    }
}
int32_t SF2FormatInstrument::getOriginalPitch(SF2LayerRegion& layerRegion) {
    SF2Sample* sample = layerRegion.getSample();
    int32_t op = sample->getOriginalPitch();
    // 参考 Gervill(Java)：根音 = SHDR 的 byOriginalPitch，
    // 区域里有 OVERRIDINGROOTKEY generator 时无条件用它（不只在 op==0/60 时才查）。
    // 否则 SHDR 根音与区域根音不一致的样本会整体错位（走音）。
    // 顺便不再有"查不到就丢区域"的兜底：现在要么返回 generator，要么返回 op，永不丢。
    auto layerRegionGenerators = layerRegion.getGenerators();
    int32_t b = getGeneratorValue(SF2Region::GENERATOR_OVERRIDINGROOTKEY, layerRegionGenerators);
    if (b != NOT_FOUND) return b;
    return op;
}
SF2FormatInstrument::SF2VolumeEnvelope SF2FormatInstrument::getVolumeEnvelope(SF2LayerRegion& lregion, SF2InstrumentRegion& instRegion, SF2Layer& layer, SF2Instrument& in) {
    SF2VolumeEnvelope e;
    int32_t sampleMode = getGeneratorValue(SF2Region::GENERATOR_SAMPLEMODES, lregion, instRegion, layer, in);
    // 1=持续循环，3=按键期间循环（循环结束后播放剩余部分）
    e.canSustain = sampleMode == 1 || sampleMode == 3;
    double delay = getGeneratorValue(SF2Region::GENERATOR_DELAYVOLENV, lregion, instRegion, layer, in);
    double attack = getGeneratorValue(SF2Region::GENERATOR_ATTACKVOLENV, lregion, instRegion, layer, in);
    double hold = getGeneratorValue(SF2Region::GENERATOR_HOLDVOLENV, lregion, instRegion, layer, in);
    double decay = getGeneratorValue(SF2Region::GENERATOR_DECAYVOLENV, lregion, instRegion, layer, in);
    double sustain = getGeneratorValue(SF2Region::GENERATOR_SUSTAINVOLENV, lregion, instRegion, layer, in);
    double release = getGeneratorValue(SF2Region::GENERATOR_RELEASEVOLENV, lregion, instRegion, layer, in);
    // timecent → 毫秒；未连接时按规范默认 -12000（≈0ms）
    e.delayMs = time(Util::clamp(delay == NOT_FOUND ? -12000.0 : delay, -12000.0, 8000.0));
    e.attackMs = time(Util::clamp(attack == NOT_FOUND ? -12000.0 : attack, -12000.0, 8000.0));
    e.holdMs = time(Util::clamp(hold == NOT_FOUND ? -12000.0 : hold, -12000.0, 8000.0));
    e.decayMs = time(Util::clamp(decay == NOT_FOUND ? -12000.0 : decay, -12000.0, 8000.0));
    // 一击样本（非循环）：AHDSREnvelop 在 decay 结束后会自动释放并结束音符（canSustain=false 时），
    // 但 SF2 规范里 EG 只是塑形音量，音符寿命由采样决定——音色库写的 decay 只决定音量曲线，
    // 不应截断采样尾音。所以一击样本的包络窗口一律覆盖整个采样，采样播完由采样器自然结束音符。
    if (!e.canSustain) {
        ModelByteBuffer* db = lregion.getSample()->getDataBuffer();
        if (db != nullptr) {
            // 16 位采样：字节数 / 2 = 帧数（与 getSampleProvider 的读取方式一致）
            double sampleMs = (double)(db->capacity() / 2) / (double)lregion.getSample()->getSampleRate() * 1000.0;
            if (e.decayMs < sampleMs) e.decayMs = sampleMs;
        }
    }
    // 未连接 RELEASEVOLENV 时给 100ms 淡出，避免松键瞬间硬切（之前听感基线也是 100ms）
    e.releaseMs = release == NOT_FOUND ? 100.0 : time(Util::clamp(release, -12000.0, 8000.0));
    // SUSTAINVOLENV 是 0.1% 衰减单位：0=满音量（规范默认），1000=静音 → 电平 = 1 - g/1000
    double sg = sustain == NOT_FOUND ? 0.0 : sustain;
    e.sustainLevel = Util::clamp01(1.0 - sg / 1000.0);
    return e;
}
u_sp<SampleProvider> SF2FormatInstrument::getSampleProvider(ModelByteBuffer& buf) {
    int64_t length = buf.capacity();
    int64_t offset = buf.arrayOffset();
    int64_t hash = offset ^ length;
    auto it = sampleMap.find(hash);
    if (it == sampleMap.end()) {
        uint8_t* byteArr = buf.array()._array;
        ShortArray arr(length / 2);
        for (u_index si = 0, bi = offset; bi < offset + length;) {
            uint16_t val = 0;
            val = byteArr[bi++];
            val |= byteArr[bi++] << 8;
            arr[si++] = val;
        }
        it = sampleMap.emplace(hash, mksp<ShortArrayProvider>(arr)).first;
    }
    return it->second;
}
void SF2FormatInstrument::putLayerRegion(SF2ExclusiveRegionAmp& amp, SF2Instrument& in, SF2InstrumentRegion& iReg, SF2LayerRegion& lReg, SF2Layer& layer) {
    int32_t op = getOriginalPitch(lReg);
    if (op == NOT_FOUND) return;
    SF2Sample* sample = lReg.getSample();
    int32_t type = sample->getSampleType();
    ModelByteBuffer* buf = sample->getDataBuffer();
    int32_t sloop = (int32_t)sample->getStartLoop();
    int32_t eloop = (int32_t)sample->getEndLoop();
    int32_t sampleMode = getGeneratorValue(SF2Region::GENERATOR_SAMPLEMODES, lReg, iReg, layer, in);
    bool sustainable = sampleMode == 1 || sampleMode == 3;  // 1=持续循环，3=按键期间循环
    int32_t exclusiveClass = getGeneratorValue(SF2Region::GENERATOR_EXCLUSIVECLASS, lReg, iReg, layer, in);
    if (exclusiveClass == NOT_FOUND || exclusiveClass < 0) exclusiveClass = 0;
    // 按 SF2 规范从 DELAY/ATTACK/HOLD/DECAY/SUSTAIN/RELEASEVOLENV generator 取包络
    // （之前是硬编码 attack=3/hold=1/decay=3000/sustain=0.5/release=100，完全忽略了音色库的包络）
    SF2VolumeEnvelope volEnv = getVolumeEnvelope(lReg, iReg, layer, in);
    int32_t fineTune = getGeneratorValue(SF2Region::GENERATOR_FINETUNE, lReg, iReg, layer, in);
    int32_t coarseTune = getGeneratorValue(SF2Region::GENERATOR_COARSETUNE, lReg, iReg, layer, in);
    if (fineTune == NOT_FOUND) fineTune = 0;
    if (coarseTune == NOT_FOUND) coarseTune = 0;
    // 参考 Gervill(Java)：SHDR 的 byPitchCorrection 进基音，粗调/微调 generator 是独立的音高偏移，
    // 两者相加（net = pitchCorrection + 100*coarseTune + fineTune，单位音分），符号为负：
    // 正校正 = 样本内容偏低，播放时按 -correction 升回去（与 Java 的
    // pitchcorrection = -rootkey*100 + pitchCorrection 完全等效）。
    // 之前两个坑：fineTune/100 塞进 getFrequencyByID(int16) 被截断，且符号写成了正。
    // 根音越界 clamp 到 0-127，避免 getFrequencyByID 的"越界返回中间键"陷阱
    int32_t cents = (int32_t)sample->getPitchCorrection() + 100 * coarseTune + fineTune;
    int32_t root = Util::clamp(op, 0, 127);
    u_freq baseFreq = tuning.getFrequencyByID(root) * pow(2.0, -(double)cents / 1200.0);
    u_sp<WaveSampler> sampler = WaveSamplerBuilder()
                                    .loop(sloop, eloop, sustainable ? WaveSampler::LOOP_LOOP : WaveSampler::LOOP_DISABLE)
                                    .sample(getSampleProvider(*buf))
                                    .sampleFreq(baseFreq, (u_sample_rate)sample->getSampleRate())
                                    .build();

    NoteProcPtr p1 = AmpBuilder()
                         .src(sampler)
                         .DAHDSR(volEnv.delayMs, volEnv.attackMs, volEnv.holdMs, volEnv.decayMs, volEnv.sustainLevel, sustainable, volEnv.releaseMs, EnvUtil::Line(), EnvUtil::Line(), EnvUtil::Line())
                         .build();
    auto layerRegionGenerators = lReg.getGenerators();
    int32_t lhKey = getGeneratorValue(SF2Region::GENERATOR_KEYRANGE, layerRegionGenerators);
    int32_t lhVel = getGeneratorValue(SF2Region::GENERATOR_VELRANGE, lReg, iReg, layer, in);
    int32_t startKey = op;
    int32_t endKey = op;
    int32_t startVel = 0;
    int32_t endVel = 0;
    if (lhKey != NOT_FOUND) {
        startKey = lhKey & 0xff;
        endKey = (lhKey >> 8) & 0xff;
    } else {
        startKey = 0;
        endKey = 127;
    }
    if (lhVel != NOT_FOUND) {
        startVel = lhVel & 0xff;
        endVel = (lhVel >> 8) & 0xff;
    } else {
        startVel = 0;
        endVel = 127;
    }
    // std::cout << "KR:" << startKey << " " << endKey << std::endl;
    // std::cout << "VR:" << startVel << " " << endVel << std::endl;
    amp.put(startKey, endKey, startVel, endVel, p1, (uint8_t)exclusiveClass);
}
