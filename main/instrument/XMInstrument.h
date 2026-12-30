#pragma once
#include "array/Array.hpp"
#include "collection/ArrayList.hpp"
#include "interface/InstrumentProvider.h"
#include "interface/NoteProcessor.h"
#include "synth/osc/sampler/WaveSampler.h"
#include "util/XMFile.h"

namespace yzrilyzr_simplesynth {
ECLASS(XMInstrument, public InstrumentProvider) {
   private:
    yzrilyzr_collection::ArrayList<NoteProcPtr> insts;
    u_sp<yzrilyzr_util::XMFile::Module> mod;

   public:
    XMInstrument(u_sp<yzrilyzr_util::XMFile::Module> mod);
    NoteProcPtr get(s_bank_id bank, s_program_id program, u_sample_rate sampleRate) override {
        if (program >= insts.size()) return nullptr;
        return insts[program]->clone();
    }
    NoteProcPtr getDrumSet(s_bank_id bank, u_sample_rate sampleRate) override { return nullptr; }
};
ECLASS(XMNoteProcessor, public NoteProcessor) {
   private:
    yzrilyzr_util::XMFile::Instrument* xmInstrument;
    std::vector<NoteProcPtr> samples;
    NoteProcPtr volEnvelop = nullptr;
    NoteProcPtr panEnvelop = nullptr;
    NoteProcPtr fadeoutEnvelop = nullptr;
    int instrumentInModIndex;
    u_sp<yzrilyzr_util::XMFile::Module> mod;
    //
    mutable int currentEffect = -1;
    mutable int currentVolCol = -1;
    mutable int effectArg = 0;
    mutable int tonePortamentoSpeed = 0;  // XM 3xx effect memory, also used by Fxx volume column
    mutable s_note_id lastTriggeredNote = -1;
    mutable s_note_id previousTriggeredNote = -1;
    mutable double portamentoIDDelta = 0;
    mutable s_note_id arpeggioIDDelta = 0;

   public:
    ~XMNoteProcessor() = default;
    XMNoteProcessor() = default;
    XMNoteProcessor(u_sp<yzrilyzr_util::XMFile::Module> mod, yzrilyzr_util::XMFile::Instrument * instrument, int instrumentInModIndex);

   private:
    static int getLoopType(yzrilyzr_util::XMFile::Loop loop_type);

   public:
    u_sample getAmp(const Note& note) const override;
    void init(ChannelConfig & cfg) override;
    bool noMoreData(const Note& note) const override;
    void cc(ChannelConfig & cfg, ChannelControl & cc) override;
    void noteOn(ChannelConfig & cfg, s_note_id id, s_note_vel vel) override;
    NoteProcPtr clone() const override;
};
}  // namespace yzrilyzr_simplesynth