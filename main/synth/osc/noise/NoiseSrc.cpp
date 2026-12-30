#include "NoiseSrc.h"

#include "SynthUtil.h"
#include "dsp/RingBuffer.h"
#include "events/Note.h"

using namespace yzrilyzr_dsp;
using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
u_sample NoiseSrc::getAmp(const Note& note) const {
    static thread_local FixedRandom random;
    u_sample r = random.next();
    return r * note.velocitySynth;
}
String NoiseSrc::toString() const { return StringFormat::object2string("NoiseSrc"); }
