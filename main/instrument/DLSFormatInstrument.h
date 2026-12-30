#pragma once
#include <map>

#include "array/SampleProvider.h"
#include "interface/InstrumentProvider.h"
#include "interface/NoteProcessor.h"
#include "io/InputStream.h"
#include "soundbank/dls/DLSInstrument.h"
#include "soundbank/dls/DLSRegion.h"
#include "soundbank/dls/DLSSample.h"
#include "soundbank/dls/DLSSoundbank.h"
#include "synth/set/NonInterpolateAmpSet.h"
#include "synth/set/RegionAmp.h"
#include "synth/util/AmpBuilder.h"
#include "tuning/EqualTemperament.h"


namespace yzrilyzr_simplesynth {
// 独占类是音色库属性，记在乐器侧而不是合成器模块里。
// 参考 SimpleDrumSet：通道从 Instrument 获取音色时（get 后紧跟的 init），
// 把独占类写入 cfg.exclusiveClass，Mixer::procNoteOn 会互斥关断同类的旧音符。
ECLASS(DLSExclusiveRegionAmp, public RegionAmp) {
   public:
    void put(uint8_t noteS, uint8_t noteE, uint8_t velS, uint8_t velE, NoteProcPtr proc, uint8_t cls);
    void init(ChannelConfig & cfg) override;

   private:
    uint8_t exclusiveClass[CHANNEL_MAX_NOTE_ID] = {0};  // 每个音符键的独占类（0=无）
};
ECLASS(DLSExclusiveDrumSet, public NonInterpolateAmpSet) {
   public:
    NonInterpolateAmpSet& add(int note, NoteProcPtr noteProcessor, uint8_t cls);
    void init(ChannelConfig & cfg) override;

   private:
    uint8_t exclusiveClass[CHANNEL_MAX_NOTE_ID] = {0};  // 每个鼓键的独占类（0=无）
};
ECLASS(DLSFormatInstrument, public InstrumentProvider) {
   private:
    u_sp<yzrilyzr_soundbank::DLSSoundbank> soundbank;
    std::map<std::pair<s_bank_id, s_program_id>, NoteProcPtr> programMap;
    std::map<s_bank_id, u_sp<DLSExclusiveDrumSet>> drumSetMap;
    EqualTemperament tuning;

   public:
    DLSFormatInstrument(yzrilyzr_io::InputStream & inputStream);
    ~DLSFormatInstrument();
    NoteProcPtr get(s_bank_id bank, s_program_id program, u_sample_rate sampleRate) override;
    NoteProcPtr getDrumSet(s_bank_id bank, u_sample_rate sampleRate) override;

   private:
    void buildInstruments();
    void buildMelodicInstrument(yzrilyzr_soundbank::DLSInstrument & instrument);
    void buildDrumInstrument(yzrilyzr_soundbank::DLSInstrument & instrument);
    void createSampler(yzrilyzr_soundbank::DLSRegion & region, AmpBuilder & builder);

    static u_time_ms timeCent2Ms(double timeCents);
    static u_normal_01 scale2Normal01(double scale);
    static u_sp<yzrilyzr_array::SampleProvider> convertToSample(yzrilyzr_soundbank::DLSSample & sample);
    static void procModulators(yzrilyzr_soundbank::DLSRegion & region, yzrilyzr_soundbank::DLSInstrument & instrument, AmpBuilder & builder);
    static float scaleToFloat(int32_t scale);
};
}  // namespace yzrilyzr_simplesynth