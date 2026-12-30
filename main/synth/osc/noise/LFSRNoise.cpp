#include "LFSRNoise.h"

#include "events/ChannelEvent.h"
#include "util/MIDIFile.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
void LFSRNoise::onRegisterParam() {
    static int32_t min = 6, max = 14;
    registerParam("ShiftCount", ParamType::Int, &shiftCount, &min, &max);
}
LFSRNoise::LFSRNoise() { shiftCount = 6; }
LFSRNoise::LFSRNoise(int32_t shiftCount) { this->shiftCount = shiftCount; }
u_sample LFSRNoise::getAmp(const Note& note) const {
    LFSRNoiseData& data = *getData(note);
    if (shiftCount == 14) {
        data.lfsrCurrent = data.nextBit(shiftCount);
    } else {
        if (note.phaseSynth - (int)note.phaseSynth > 0.5) {
            if (!data.lfsrUpdate) {
                data.lfsrUpdate = true;
                data.lfsrCurrent = data.nextBit(shiftCount);
            }
        } else
            data.lfsrUpdate = false;
    }
    return (data.lfsrCurrent * 2 - 1) * note.velocitySynth;
}
int32_t LFSRNoiseData::nextBit(int32_t shiftCount) {
    int32_t lfsr = this->lfsr;
    int32_t feedback = (lfsr & 1) ^ ((lfsr >> 1) & 1);
    lfsr >>= 1;
    feedback ^= ((lfsr >> shiftCount) & 1);
    lfsr |= feedback << 14;
    this->lfsr = lfsr;
    return lfsr & 1;
}
void LFSRNoise::cc(ChannelConfig& cfg, ChannelControl& cc) {
    if (cc.control == MIDIFile::CC::DATA_ENTRY_MSB) {
        if (cfg.nrpn.select == 16320) {
            shiftCount = cfg.nrpn.dataMSB >= 64 ? 14 : 6;
        }
    }
}
LFSRNoiseData* LFSRNoise::init(LFSRNoiseData* data, const Note& note) const {
    if (data == nullptr) {
        data = new LFSRNoiseData();
    }
    data->lfsr = 0x4000;
    data->lfsrCurrent = 0;
    data->lfsrUpdate = false;
    return data;
}
NoteProcPtr LFSRNoise::clone() const { return mksp<LFSRNoise>(shiftCount); }
String LFSRNoise::toString() const { return StringFormat::object2string("LFSRNoise", shiftCount); }
