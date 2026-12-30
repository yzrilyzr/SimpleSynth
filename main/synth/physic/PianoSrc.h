#pragma once
#include "SimpleSynth.h"
#include "SynthUtil.h"
#include "events/NoteData.hpp"
#include "interface/NoteProcessor.h"
#include "piano/PianoKey.h"
#include "piano/PianoKeyParameters.h"
#include "piano/PianoSoundBoard.h"
#include "piano/PianoSoundBoardParameters.h"

namespace yzrilyzr_simplesynth {
ECLASS(PianoSrc, public NoteProcessor, NoteData<PianoKey>) {
   public:
    PianoKeyParameters keyParams[CHANNEL_MAX_NOTE_ID];
    PianoSoundBoardParameters soundboardParameters;

   private:
    PianoSoundBoard soundboard;
    // PianoKey pianoKeys[CHANNEL_MAX_NOTE_ID];
    // bool isInSynth[CHANNEL_MAX_NOTE_ID];
    // bool onState[CHANNEL_MAX_NOTE_ID];
   public:
    PianoSrc();
    u_sample getAmp(const Note& note) const override;
    void init(ChannelConfig & cfg) override;
    void postProcess(u_sample * input, u_index length) override;
    bool noMoreData(const Note& note) const override;
    void cc(ChannelConfig & cfg, ChannelControl & cc) override;
    NoteProcPtr clone() const override;
    PianoKey* init(PianoKey * data, const Note& note) const override;
    void noteOn(ChannelConfig & cfg, s_note_id id, s_note_vel vel) override;
    void noteOff(ChannelConfig & cfg, s_note_id id, s_note_vel vel) override;
    U_CLASS_INFO(PianoSrc);
};
}  // namespace yzrilyzr_simplesynth