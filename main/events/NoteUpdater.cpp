#include "NoteUpdater.h"

#include "Note.h"
#include "dsp/FastSin.h"
#include "events/ChannelConfig.h"
#include "interface/NoteTuning.h"
#include "interpolator/Interpolator.h"
#include "lang/Math.h"
#include "util/Util.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_interpolator;
using namespace yzrilyzr_simplesynth;
void NoteUpdater::preUpdateNote(Note& note, const ChannelConfig& cfg) {
    // 计算音高调制效果
    float idModDelta = cfg.noteTransponse->val + cfg.ChannelPitchBend * cfg.PitchBendRange + cfg.CoarseTune + cfg.FineTune + note.pitchBend;

    // 调制效果计算
    double modValue = 0;
    if (cfg.Modulation > 0 && note.passedTime > cfg.ModDelay) {
        modValue = (double)cfg.Modulation * (double)cfg.ModDepth * fast_sin((note.passedTime - (double)cfg.ModDelay) * Math::TAU * (double)cfg.ModRate, cfg.ModRate);
        idModDelta += modValue;
    }

    // 滑音处理
    if (cfg.Portamento && cfg.PortamentoTime != 0) {
        u_time x = Util::clamp01(note.passedTime / cfg.PortamentoTime);
        note.portamentoDeltaID = (x - 1) * (note.id - note.lastPortamentoID);
    }

    idModDelta += note.portamentoDeltaID;

    // 更新音符状态
    note.passedTime = cfg.currentTime - note.startAtTime;
    note.closedPassedTime = cfg.currentTime - note.closedAtTime;
    note.freqSynth = cfg.tuning->getFrequencyByID(note.id);
    //  应用音高调制效果
    note.freqSynth *= getFreqCorrectionCoeff(idModDelta);

    // 设置音符速度
    if (note._lastVelocity != note.velocity) {
        note._lastVelocity = note.velocity;
        note.velocityMapped = cfg.velocityMap->y(note.velocity);
    }
    note.velocitySynth = note.velocityMapped * static_cast<s_note_vel>(1 + 0.6 * modValue) * static_cast<s_note_vel>(cfg.Expression);
}
void NoteUpdater::postUpdateNote(Note& note, const ChannelConfig& cfg) {
    note.phaseSynth += note.freqSynth * cfg.deltaTime;
    note.dataInvalidated = false;
}
float NoteUpdater::getFreqCorrectionCoeff(float semitones) { return Math::pow(2.0f, semitones / 12.0f); }

void NoteUpdater::noteOn(Note& note, ChannelConfig& cfg, s_note_id id, s_note_vel velocity) {
    // Capture the previous pitch before overwriting note.id. The same pooled Note
    // object may be reused for the next note, so cfg.lastNote can point to `note`.
    s_note_id previousId = note.id;
    if (cfg.lastNote != nullptr && cfg.lastNote != &note) previousId = cfg.lastNote->id;

    note.id = id;
    note.velocity = velocity;
    note.velocitySynth = 0;
    note.freqSynth = cfg.tuning->getFrequencyByID(id);
    note.phaseSynth = 0;
    note.startAtTime = cfg.currentTime;
    note.passedTime = 0;
    note.closedAtTime = 0;
    note.forceCloseAtTime = 0;
    note.closedPassedTime = 0;
    note.dataInvalidated = true;
    note.noMoreData = false;
    note.lastPortamentoID = previousId;
    note.portamentoDeltaID = 0;
    note.pitchBend = 0;
    cfg.lastNote = &note;
    cfg.noteHoldMap[id] = true;
}
void NoteUpdater::noteOff(Note& note, const ChannelConfig& cfg, s_note_vel velocity) { note.requestClose(cfg); }
