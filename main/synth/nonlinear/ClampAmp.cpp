#include "ClampAmp.h"

#include "dsp/DSP.h"
#include "lang/StringFormat.hpp"
#include "util/Util.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
void ClampAmp::onRegisterParam() {
    AmpUnaryComposition::onRegisterParam();
    RegisterUtil::registerParamGain(*this, "InputGain", &inputGain);
    RegisterUtil::registerParamGain(*this, "Clamp", &clamp);
    RegisterUtil::registerParamGain(*this, "OutputGain", &outputGain);
}
ClampAmp::ClampAmp(NoteProcPtr a, u_sample inputGain, u_sample clamp, u_sample outputGain) : AmpUnaryComposition(a) {
    this->inputGain = inputGain;
    this->outputGain = outputGain;
    this->clamp = abs(clamp);
}
ClampAmp::ClampAmp() : AmpUnaryComposition(nullptr) {}
u_sample ClampAmp::getAmp(const Note& note) const { return Util::clamp(inputGain * a->getAmp(note), -clamp, clamp) * outputGain; }
NoteProcPtr ClampAmp::clone() const { return mksp<ClampAmp>(a->clone(), inputGain, clamp, outputGain); }
String ClampAmp::toString() const { return StringFormat::object2string("ClampAmp", a, inputGain, clamp, outputGain); }
