#include "SineWaveTable.h"

#include "dsp/FastSin.h"
#include "events/ChannelConfig.h"
#include "events/Note.h"
#include "interface/NoteTuning.h"

using namespace yzrilyzr_array;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
SineWaveTable::~SineWaveTable() {}

SineWaveTable::SineWaveTable(double baseFreq, const Array<SineWTArg>& freqAndAmp) {
    this->aa = freqAndAmp;
    this->baseFreq = baseFreq;
}
u_sample SineWaveTable::getAmp(const Note& note) const {
    u_freq notef = note.cfg->tuning->getFrequencyByID(note.id);
    u_sample y = 0;
    for (auto& b : aa) {
        u_freq fMul = b.freq / baseFreq;
        u_freq ff = fMul * notef;
        if (ff > 20000) continue;
        u_phase x = b.initPhase + note.phaseSynth * fMul;
        y += b.amp * fast_sin(x * Math::TAU, ff);
    }
    return y * note.velocitySynth;
}
NoteProcPtr SineWaveTable::clone() const { return mksp<SineWaveTable>(baseFreq, aa); }