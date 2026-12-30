#include "events/ChannelConfig.h"

#include "events/ChannelEvent.h"
#include "instrument/SimpleMIDIInstrument.h"
#include "interface/IMixer.h"
#include "interpolator/PowInterpolator.h"
#include "tuning/EqualTemperament.h"

using namespace yzrilyzr_interpolator;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_lang;

using namespace yzrilyzr_simplesynth;
ChannelConfig::~ChannelConfig() {}
void ChannelConfig::postInstantEvent(u_up<ChannelEvent> event) {
    if (mixer != nullptr) mixer->sendInstantEvent(std::move(event));
}
void ChannelConfig::setOnlyChannelConfig(const ChannelConfig& other) {
    Sustain = other.Sustain;
    MonoMode = other.MonoMode;
    Portamento = other.Portamento;
    PortamentoTime = other.PortamentoTime;
    Legato = other.Legato;
    Sostenuto = other.Sostenuto;
    SoftPedal = other.SoftPedal;
    IsDrumChannel = other.IsDrumChannel;
    Modulation = other.Modulation;
    ModRate = other.ModRate;
    ModDelay = other.ModDelay;
    ModDepth = other.ModDepth;
    Volume = other.Volume;
    Pan = other.Pan;
    ChannelPitchBend = other.ChannelPitchBend;
    PitchBendRange = other.PitchBendRange;
    Detune = other.Detune;
    Expression = other.Expression;
    Breath = other.Breath;
    Foot = other.Foot;
    FineTune = other.FineTune;
    CoarseTune = other.CoarseTune;
    Bank = other.Bank;
    Program = other.Program;
    lastNote = other.lastNote;
    noteProcessor = other.noteProcessor;
    tuning = other.tuning;
    velocityMap = other.velocityMap;
    dsp3d = other.dsp3d;
    instrument = other.instrument;
    noteTransponse = other.noteTransponse;
    rpn.set(other.rpn);
    nrpn.set(other.nrpn);
    enableNotePan = other.enableNotePan;
    memcpy(noteHoldMap, other.noteHoldMap, sizeof(bool) * CHANNEL_MAX_NOTE_ID);
    memcpy(sostenutoLock, other.sostenutoLock, sizeof(bool) * CHANNEL_MAX_NOTE_ID);
    memcpy(notePan, other.notePan, sizeof(float) * CHANNEL_MAX_NOTE_ID);
    memcpy(exclusiveClass, other.exclusiveClass, sizeof(uint8_t) * CHANNEL_MAX_NOTE_ID);
}
void ChannelConfig::allNotesOff() {
    for (u_index i = 0; i < CHANNEL_MAX_NOTE_ID; i++) {
        noteHoldMap[i] = false;
    }
}
void ChannelConfig::sostenutoChange() {
    if (Sostenuto) {
        if (Sustain) {
            // 延音锁定全部音符
            std::fill(sostenutoLock, sostenutoLock + CHANNEL_MAX_NOTE_ID, true);
            return;
        }
        // 非延音，锁定当前按下的音符
        for (u_index i = 0; i < CHANNEL_MAX_NOTE_ID; i++) {
            if (noteHoldMap[i]) sostenutoLock[i] = true;
        }
        return;
    }
    // 解除所有锁定
    std::fill(sostenutoLock, sostenutoLock + CHANNEL_MAX_NOTE_ID, false);
}


void ChannelConfig::reset() {
    Pan = 0;
    Volume = 0.7f;
    Expression = 1;
    Breath = 1;
    Foot = 1;
    ChannelPitchBend = 0;
    PitchBendRange = 2;
    Detune = 0.0f;
    Modulation = 0;
    ModDelay = 0.3f;
    ModDepth = 0.5f;
    ModRate = 5.0f;
    FineTune = 0;
    CoarseTune = 0;
    Sustain = false;
    Legato = false;
    SoftPedal = false;
    IsDrumChannel = false;
    MonoMode = false;
    Sostenuto = false;
    Portamento = false;
    PortamentoTime = 0;
    rpn.reset();
    nrpn.reset();
    Bank = -1;
    Program = -1;
    memset(noteHoldMap, 0, sizeof(bool) * CHANNEL_MAX_NOTE_ID);
    memset(sostenutoLock, 0, sizeof(bool) * CHANNEL_MAX_NOTE_ID);
    memset(notePan, 0, sizeof(float) * CHANNEL_MAX_NOTE_ID);
    memset(exclusiveClass, 0, sizeof(uint8_t) * CHANNEL_MAX_NOTE_ID);
}
void ChannelConfig::setContext(IMixer* mixer, IChannel* channel) {
	this->mixer = mixer;
	this->channel = channel;
}
void ChannelConfig::setNoteProcessor(NoteProcPtr val) {
	sp_noteProcessor = val;
	noteProcessor = val.get();
}
void ChannelConfig::setNoteTuning(u_sp<NoteTuning> val) {
    sp_tuning = val;
    tuning = val.get();
}
void ChannelConfig::setNoteVelocityMap(u_sp<Interpolator> val) {
    sp_velocityMap = val;
    velocityMap = val.get();
}
void ChannelConfig::setInstrumentProvider(u_sp<InstrumentProvider> instr) {
    sp_instrument = instr;
    instrument = instr.get();
}
void ChannelConfig::set3DEffect(u_sp<DSP3D> dsp3d) {
    this->sp_dsp3d = dsp3d;
    this->dsp3d = dsp3d.get();
}
void ChannelConfig::setNoteTransponse(u_sp<SharedValue> val) {
    this->sp_noteTransponse = val;
    this->noteTransponse = val.get();
}
void ChannelConfig::set(const ChannelConfig& other) {
    setOnlyChannelConfig(other);
    sp_noteProcessor = other.sp_noteProcessor;
    sp_instrument = other.sp_instrument;
    sp_noteTransponse = other.sp_noteTransponse;
    sp_dsp3d = other.sp_dsp3d;
    sp_velocityMap = other.sp_velocityMap;
    sp_tuning = other.sp_tuning;
    // Keep the raw access pointers consistent with the shared owners copied above.
    noteProcessor = sp_noteProcessor.get();
    instrument = sp_instrument.get();
    noteTransponse = sp_noteTransponse.get();
    dsp3d = sp_dsp3d.get();
    velocityMap = sp_velocityMap.get();
    tuning = sp_tuning.get();
    if (mixer == nullptr) mixer = other.mixer;
    if (channel == nullptr) channel = other.channel;
}
u_sp<ChannelConfig> ChannelConfig::DefaultConfig() {
    u_sp<ChannelConfig> p = mksp<ChannelConfig>();
    p->setNoteTuning(mksp<EqualTemperament>());
    p->setInstrumentProvider(mksp<SimpleMIDIInstrument>());
    p->setNoteVelocityMap(mksp<PowInterpolator>(2));
    p->setNoteTransponse(mksp<SharedValue>(0.0f));
    return p;
}
