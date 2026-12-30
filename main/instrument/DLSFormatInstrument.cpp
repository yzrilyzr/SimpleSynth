#include "DLSFormatInstrument.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>

#include "SimpleSynth.h"
#include "SynthUtil.h"
#include "array/Array.hpp"
#include "array/SampleProvider.h"
#include "collection/ArrayList.hpp"
#include "interface/NoteProcessor.h"
#include "io/InputStream.h"
#include "lang/Math.h"
#include "soundbank/dls/DLSInstrument.h"
#include "soundbank/dls/DLSModulator.h"
#include "soundbank/dls/DLSRegion.h"
#include "soundbank/dls/DLSSample.h"
#include "soundbank/dls/DLSSampleLoop.h"
#include "soundbank/dls/DLSSampleOptions.h"
#include "soundbank/dls/DLSSoundbank.h"
#include "synth/enveloper/AHDSREnvelop.h"
#include "synth/osc/sampler/WaveSampler.h"
#include "synth/set/NonInterpolateAmpSet.h"
#include "synth/set/RegionAmp.h"
#include "synth/util/AmpBuilder.h"
#include "synth/util/AmplitudeSources.h"
#include "synth/util/EnvUtil.h"
#include "util/Util.h"
#include "yzrutil.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_collection;
using namespace yzrilyzr_io;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_array;
using namespace yzrilyzr_soundbank;

using namespace yzrilyzr_simplesynth;
void DLSExclusiveRegionAmp::put(uint8_t noteS, uint8_t noteE, uint8_t velS, uint8_t velE, NoteProcPtr proc, uint8_t cls) {
    if (cls != 0) {
        for (u_index id = noteS; id <= noteE; id++) exclusiveClass[id] = cls;
    }
    RegionAmp::put(noteS, noteE, velS, velE, proc);
}
void DLSExclusiveRegionAmp::init(ChannelConfig &cfg) {
    RegionAmp::init(cfg);
    // 通道获取音色时（init 紧随 get 之后被 Mixer 调用）把独占类写入 cfg
    for (int i = 0; i < CHANNEL_MAX_NOTE_ID; i++) {
        if (exclusiveClass[i] != 0) cfg.exclusiveClass[i] = exclusiveClass[i];
    }
}
NonInterpolateAmpSet &DLSExclusiveDrumSet::add(int note, NoteProcPtr noteProcessor, uint8_t cls) {
    if (cls != 0) exclusiveClass[note] = cls;
    return NonInterpolateAmpSet::add(note, noteProcessor);
}
void DLSExclusiveDrumSet::init(ChannelConfig &cfg) {
    NonInterpolateAmpSet::init(cfg);
    for (int i = 0; i < CHANNEL_MAX_NOTE_ID; i++) {
        if (exclusiveClass[i] != 0) cfg.exclusiveClass[i] = exclusiveClass[i];
    }
}
u_time_ms DLSFormatInstrument::timeCent2Ms(double tc) {
    if (tc <= -32768.0 * 65536.0) return 0.0;
    return pow(2.0, tc / (65536.0 * 1200.0)) * 1000.0;
}
u_normal_01 DLSFormatInstrument::scale2Normal01(double scale) {
    // DLS V_SUSTAIN：0.1% 单位（0~1000，1000=满音量）。
    // 规范里 scale 是 16.16 定点（1000 → 65536000，÷65536÷1000 = 1.0）；
    // 但有的文件（如 Windows gm.dls）直接存 0.1% 整数（1000=满）。
    // 按 16.16 解释出来 <0.001（即 scale 小于 1 个 0.1% 单位对应的 65536）而 scale 本身 >0 时，
    // 说明文件存的是直接单位，改按 scale/1000 解释——否则钢琴这类音色 sustain 会被算成 ≈0，
    // 衰减到静音后整个音符听不到。
    double level = scale / 65536.0 / 1000.0;
    if (level < 0.001 && scale > 0.0) level = scale / 1000.0;
    return static_cast<u_normal_01>(Util::clamp01(level));
}
u_sp<SampleProvider> DLSFormatInstrument::convertToSample(DLSSample &sample) {
    UByteArray byteArr = sample.getDataBuffer()->array();
    switch (sample.format) {
        case DLSSampleFormat::SIGNED:
            if (sample.bits == 16) {
                ShortArray arr(byteArr.length / 2);
                for (u_index si = 0, bi = 0; bi < byteArr.length;) {
                    uint16_t val = 0;
                    val = byteArr[bi++];
                    val |= (byteArr[bi++]) << 8;
                    arr[si++] = val;
                }
                return mksp<ShortArrayProvider>(arr);
            } else if (sample.bits == 8) {
                Array<int8_t> arr(byteArr.length);
                memcpy(arr._array, byteArr._array, byteArr.length);
                return mksp<ByteArrayProvider>(arr);
            }
            break;

        case DLSSampleFormat::UNSIGNED:
            if (sample.bits == 8) {
                // ByteArrayProvider interprets bytes as signed 8-bit PCM;
                // convert unsigned 0..255 to centered signed representation.
                Array<int8_t> arr(byteArr.length);
                for (u_index i = 0; i < byteArr.length; i++) {
                    arr[i] = static_cast<int8_t>(static_cast<int32_t>(byteArr[i]) - 128);
                }
                return mksp<ByteArrayProvider>(arr);
            }
            break;

        case DLSSampleFormat::FLOAT:
            if (sample.bits == 32) {
                FloatArray arr(byteArr.length / 4);
                for (u_index si = 0, bi = 0; bi < byteArr.length;) {
                    uint32_t val = 0;
                    val = byteArr[bi++];
                    val |= byteArr[bi++] << 8;
                    val |= byteArr[bi++] << 16;
                    val |= byteArr[bi++] << 24;
                    uint32_t *valp = &val;
                    arr[si++] = *((float *)valp);
                }
                return mksp<FloatArrayProvider>(arr);
            }
            break;
    }

    return nullptr;
}
void DLSFormatInstrument::procModulators(DLSRegion &region, DLSInstrument &instrument, AmpBuilder &builder) {
    struct Env {
        u_time_ms delayTime = 0.0;
        u_time_ms attackTime = 10.0;
        u_time_ms holdTime = 0.0;
        u_time_ms decayTime = 1000.0;
        u_time_ms releaseTime = 100.0;
        double sustainLevel = 0.0;
        bool canSustain = false;
    };
    Env eg1, eg2;
    HashMap<int32_t, u_sp<DLSModulator>> currentDstModulators;
    for (auto &modulatorPtr : instrument.getModulators()) {
        int32_t destination = modulatorPtr->getDestination();
        currentDstModulators.put(destination, modulatorPtr);
    }
    for (auto &modulatorPtr : region.getModulators()) {
        int32_t destination = modulatorPtr->getDestination();
        currentDstModulators.put(destination, modulatorPtr);
    }
    for (auto &ent : currentDstModulators.entries()) {
        auto &modulator = *ent.second;
        int32_t source = modulator.getSource();
        int32_t destination = modulator.getDestination();
        int32_t scale = modulator.getScale();
        switch (destination) {
            case DLSModulator::CONN_DST_GAIN:
                break;
            case DLSModulator::CONN_DST_PITCH:
                break;
            case DLSModulator::CONN_DST_PAN:
                break;
            case DLSModulator::CONN_DST_LFO_FREQUENCY:
                break;
            case DLSModulator::CONN_DST_LFO_STARTDELAY:
                break;
            case DLSModulator::CONN_DST_EG1_DELAYTIME:
                eg1.delayTime = timeCent2Ms(scale);
                break;
            case DLSModulator::CONN_DST_EG1_ATTACKTIME:
                eg1.attackTime = timeCent2Ms(scale);
                break;
            case DLSModulator::CONN_DST_EG1_DECAYTIME:
                // gm.dls 等音色库把衰减写成"键位/力度调制"（source 非 NONE）：
                // 实测钢琴 scale=-260767744，直接按时间cents 解释只有约 100ms，
                // 严格按规范直读就会"太短"。×32 是恢复旧听感（钢琴 3s+ 缓衰减）的补偿。
                if (source == DLSModulator::CONN_SRC_NONE) {
                    eg1.decayTime = timeCent2Ms(scale);
                } else {
                    eg1.decayTime = timeCent2Ms(scale) * 32;
                }
                break;
            case DLSModulator::CONN_DST_EG1_SUSTAINLEVEL:
                eg1.sustainLevel = scale2Normal01(scale);
                break;
            case DLSModulator::CONN_DST_EG1_RELEASETIME:
                eg1.releaseTime = timeCent2Ms(scale);
                break;
            case DLSModulator::CONN_DST_EG2_DELAYTIME:
                eg2.delayTime = timeCent2Ms(scale);
                break;
            case DLSModulator::CONN_DST_EG2_ATTACKTIME:
                eg2.attackTime = timeCent2Ms(scale);
                break;
            case DLSModulator::CONN_DST_EG2_DECAYTIME:
                eg2.decayTime = timeCent2Ms(scale);
                break;
            case DLSModulator::CONN_DST_EG2_SUSTAINLEVEL:
                eg2.sustainLevel = scale2Normal01(scale);
                break;
            case DLSModulator::CONN_DST_EG2_RELEASETIME:
                eg2.releaseTime = timeCent2Ms(scale);
                break;
            default:
                break;
        }
    }
    // 与旧听感一致（gm.dls 钢琴实测 sustain=0 + 键位调制衰减 100ms，
    // 严格按规范解释会在 100ms 后静音——"太短"）：
    // GM 可持续类（管风琴/弦乐/铜管/木管/合成 pad 等）sustain 强制 0.7 持续；
    // 其余（钢琴/吉他/鼓/打击类）衰减到底后自然结束。
    eg1.canSustain = SynthUtil::isInstrumentProviderSustainable(instrument.getPreset());
    if (eg1.canSustain)
        eg1.sustainLevel = 0.7;
    else
        eg1.sustainLevel = 0;
    builder.DAHDSR(Math::max(0.0, eg1.delayTime), Math::max(0.0, eg1.attackTime), Math::max(0.0, eg1.holdTime), Math::max(0.0, eg1.decayTime), Util::clamp01(eg1.sustainLevel), eg1.canSustain,
                   Math::max(0.0, eg1.releaseTime),
                   EnvUtil::Pow(5),  // 攻击曲线
                   EnvUtil::Pow(5),  // 衰减曲线
                   EnvUtil::Pow(5)   // 释放曲线
    );
}
float DLSFormatInstrument::scaleToFloat(int32_t scale) {
    // 1. 解析整数部分：高16位，直接作为有符号整数（保留符号位）
    int16_t intPart = static_cast<int16_t>(scale >> 16);  // 关键：用int16_t接收，自动处理符号
    // 2. 解析小数部分：低16位，无符号（0~65535 → 0.0~1.0）
    uint16_t fracPart = static_cast<uint16_t>(scale & 0xFFFF);
    // 3. 合并：整数部分 + 小数部分/65536.0
    return static_cast<float>(intPart) + (fracPart / 65536.0f);
}
DLSFormatInstrument::DLSFormatInstrument(InputStream &inputStream) {
    soundbank = mksp<DLSSoundbank>(inputStream);
    buildInstruments();
    soundbank = nullptr;
}

DLSFormatInstrument::~DLSFormatInstrument() {}

NoteProcPtr DLSFormatInstrument::get(s_bank_id bank, s_program_id program, u_sample_rate sampleRate) {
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

NoteProcPtr DLSFormatInstrument::getDrumSet(s_bank_id bank, u_sample_rate sampleRate) {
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
void DLSFormatInstrument::buildInstruments() {
    auto instruments = soundbank->getInstruments();
    for (auto &instrument : instruments) {
        if (auto dlsInstrument = U_INSTANCE_OF_PTR(DLSInstrument, instrument)) {
            if (dlsInstrument->druminstrument) {
                buildDrumInstrument(*dlsInstrument);
            } else {
                buildMelodicInstrument(*dlsInstrument);
            }
        }
    }
}

void DLSFormatInstrument::buildMelodicInstrument(DLSInstrument &instrument) {
    auto noteSrc = mksp<DLSExclusiveRegionAmp>();

    for (auto &region : instrument.getRegions()) {
        AmpBuilder builder;
        createSampler(*region, builder);
        procModulators(*region, instrument, builder);
        auto envelopedSampler = builder.build();
        // 设置键位范围
        int keyFrom = region->getKeyfrom();
        int keyTo = region->getKeyto();
        int velFrom = region->getVelfrom();
        int velTo = region->getVelto();
        int cls = region->getExclusiveClass();
        // SELFNONEXCLUSIVE：同类不互斥自身，只互斥别的音色；当前 Mixer 机制无法区分音色，
        // 近似处理：置 0 避免同类音符互相掐断
        if ((region->getFusoptions() & DLSRegion::OPTION_SELFNONEXCLUSIVE) != 0) cls = 0;
        noteSrc->put(keyFrom, keyTo, velFrom, velTo, envelopedSampler, (uint8_t)cls);
    }
    noteSrc->build();
    programMap[{instrument.getBank(), instrument.getPreset()}] = noteSrc;
}

void DLSFormatInstrument::buildDrumInstrument(DLSInstrument &instrument) {
    s_bank_id bank = instrument.getBank();
    u_sp<DLSExclusiveDrumSet> drumSet = U_INSTANCE_OF_PTR(DLSExclusiveDrumSet, getDrumSet(bank, 0));
    if (drumSet == nullptr) {
        drumSet = mksp<DLSExclusiveDrumSet>();
        drumSetMap[bank] = drumSet;
    }
    for (auto &region : instrument.getRegions()) {
        AmpBuilder builder;
        createSampler(*region, builder);
        procModulators(*region, instrument, builder);
        auto envelopedSampler = builder.build();
        // 鼓组使用特定的键位
        int key = region->getKeyfrom();  // 通常鼓组每个区域对应一个键位
        int keyTo = region->getKeyto();
        int cls = region->getExclusiveClass();
        if ((region->getFusoptions() & DLSRegion::OPTION_SELFNONEXCLUSIVE) != 0) cls = 0;
        if (!drumSet->has(key)) drumSet->add(key, envelopedSampler, (uint8_t)cls);
    }
}

void DLSFormatInstrument::createSampler(DLSRegion &region, AmpBuilder &builder) {
    auto samplePtr = region.getSample();
    if (!samplePtr) return;
    DLSSample &sample = *samplePtr;
    auto optionsPtr = region.getSampleoptions();
    if (!optionsPtr) optionsPtr = sample.getSampleoptions();
    if (!optionsPtr) return;
    DLSSampleOptions &options = *optionsPtr;
    auto data = sample.getDataBuffer();
    if (!data) return;
    auto sampleData = convertToSample(sample);
    if (!sampleData) return;
    // 设置循环信息
    int loopStart = 0;
    int loopEnd = 0;
    int loopType = WaveSampler::LOOP_DISABLE;
    if (!options.getLoops().isEmpty()) {
        auto &loop = options.getLoops()[0];
        loopStart = loop->getStart();
        loopEnd = loop->getStart() + loop->getLength();
        loopType = (loop->getType() == DLSSampleLoop::LOOP_TYPE_FORWARD) ? WaveSampler::LOOP_LOOP : WaveSampler::LOOP_DISABLE;
    }
    WaveSamplerBuilder wb;
    wb.sample(sampleData);
    if (loopType != WaveSampler::LOOP_DISABLE) {
        wb.loop(loopStart, loopEnd, loopType);
    }
    // 计算音高校正：unity note 是整数根音（走调律表，尊重当前调律/主音高），
    // finetune 是音分。参考 Gervill(Java)：pitchcorrection = -unitynote*100 + finetune，
    // 即正 finetune = 样本内容偏低，播放时按 -finetune 升回去，等效于
    // baseFreq = freq(unitynote) * 2^( -finetune/1200 )。
    // 之前把 finetune/100 塞进 getFrequencyByID(int16)，小数被截断、音分全丢
    if (options.unitynote > 0) {
        int32_t root = Util::clamp((int32_t)options.unitynote, 0, 127);
        u_freq originalFreq = tuning.getFrequencyByID(root) * pow(2.0, (double)-options.finetune / 1200.0);
        wb.sampleFreq(originalFreq, sample.samplerate);
    } else {
        u_freq originalFreq = tuning.getFrequencyByID(60);
        wb.sampleFreq(originalFreq, sample.samplerate);
    }
    builder.src(wb.build());
    if (options.attenuation != 0) {
        double volumeAttenuationDB = options.attenuation / 65536.0 / 100.0;
        double volumeMultiplier = pow(10.0, -volumeAttenuationDB / 20.0);
        builder.mul(volumeMultiplier);
    }
}
