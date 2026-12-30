#pragma once
#include <map>

#include "array/Array.hpp"
#include "collection/ArrayList.hpp"
#include "collection/HashMap.hpp"
#include "interface/InstrumentProvider.h"
#include "soundbank/ModelByteBuffer.h"
#include "soundbank/sf2/SF2Instrument.h"
#include "soundbank/sf2/SF2InstrumentRegion.h"
#include "soundbank/sf2/SF2Layer.h"
#include "soundbank/sf2/SF2LayerRegion.h"
#include "soundbank/sf2/SF2Soundbank.h"
#include "synth/set/NonInterpolateAmpSet.h"
#include "synth/set/RegionAmp.h"
#include "tuning/EqualTemperament.h"

namespace yzrilyzr_simplesynth {
// 独占类是音色库属性，记在乐器侧而不是合成器模块里。
// 参考 SimpleDrumSet：通道从 Instrument 获取音色时（get 后紧跟的 init），
// 把独占类写入 cfg.exclusiveClass，Mixer::procNoteOn 会互斥关断同类的旧音符。
ECLASS(SF2ExclusiveRegionAmp, public RegionAmp) {
   public:
    void put(uint8_t noteS, uint8_t noteE, uint8_t velS, uint8_t velE, NoteProcPtr proc, uint8_t cls);
    void init(ChannelConfig & cfg) override;

   private:
    uint8_t exclusiveClass[CHANNEL_MAX_NOTE_ID] = {0};  // 每个音符键的独占类（0=无）
};
ECLASS(SF2ExclusiveDrumSet, public NonInterpolateAmpSet) {
   public:
    NonInterpolateAmpSet& add(int note, NoteProcPtr noteProcessor, uint8_t cls);
    void init(ChannelConfig & cfg) override;

   private:
    uint8_t exclusiveClass[CHANNEL_MAX_NOTE_ID] = {0};  // 每个鼓键的独占类（0=无）
};
ECLASS(SF2FormatInstrument, public InstrumentProvider) {
   private:
    static constexpr int NOT_FOUND = 48964944;
    std::map<std::pair<s_bank_id, s_program_id>, NoteProcPtr> programMap;
    std::map<s_bank_id, u_sp<NonInterpolateAmpSet>> drumSetMap;
    std::unordered_map<int64_t, u_sp<yzrilyzr_array::SampleProvider>> sampleMap;
    EqualTemperament tuning;
    u_sp<yzrilyzr_soundbank::SF2Soundbank> sbx;

   public:
    struct SF2VolumeEnvelope {
        double delayMs = 0.0;
        double attackMs = 0.0;
        double holdMs = 0.0;
        double decayMs = 0.0;
        double sustainLevel = 1.0;
        double releaseMs = 0.0;
        bool canSustain = false;
    };

   public:
    NoteProcPtr get(s_bank_id bank, s_program_id program, u_sample_rate sampleRate) override;
    NoteProcPtr getDrumSet(s_bank_id bank, u_sample_rate sampleRate) override;
    SF2FormatInstrument(yzrilyzr_io::InputStream & inputStream);
    ~SF2FormatInstrument();

   private:
    void putDrumSet(yzrilyzr_soundbank::SF2Instrument & in);
    void putInst(yzrilyzr_soundbank::SF2Instrument & in);
    void putLayerRegion(SF2ExclusiveRegionAmp & amp, yzrilyzr_soundbank::SF2Instrument & in, yzrilyzr_soundbank::SF2InstrumentRegion & instRegion, yzrilyzr_soundbank::SF2LayerRegion & layerRegion,
                        yzrilyzr_soundbank::SF2Layer & layer);
    SF2VolumeEnvelope getVolumeEnvelope(yzrilyzr_soundbank::SF2LayerRegion & lregion, yzrilyzr_soundbank::SF2InstrumentRegion & instRegion, yzrilyzr_soundbank::SF2Layer & layer,
                                        yzrilyzr_soundbank::SF2Instrument & in);
    int32_t getGeneratorValue(int32_t id, yzrilyzr_soundbank::SF2LayerRegion& lregion, yzrilyzr_soundbank::SF2InstrumentRegion& instRegion, yzrilyzr_soundbank::SF2Layer& layer,
                              yzrilyzr_soundbank::SF2Instrument& in);
    int32_t getGeneratorValue(int32_t id, u_sp<yzrilyzr_collection::HashMap<int32_t, int16_t>> g1);
    void addSamplerByID(int32_t id, int32_t vel, NoteProcPtr sampler);
    int32_t getOriginalPitch(yzrilyzr_soundbank::SF2LayerRegion & layerRegion);
    u_sp<yzrilyzr_array::SampleProvider> getSampleProvider(yzrilyzr_soundbank::ModelByteBuffer & buf);
    static double time(double in);
};
}  // namespace yzrilyzr_simplesynth