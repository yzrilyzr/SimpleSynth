#include "SawWave.h"

#include "events/Note.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
u_sample SawWave::getAmp(const Note& note) const {
    u_phase ft = note.phaseSynth;
    ft = ft - (int)ft;
    ft = ft * 2.0 - 1.0;
    return ft * note.velocitySynth;
}
String SawWave::toString() const { return StringFormat::object2string("SawWave"); }
