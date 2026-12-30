#include "AmpRatioMixer.h"

#include "dsp/DSP.h"
#include "lang/StringFormat.hpp"

using namespace yzrilyzr_lang;
using namespace yzrilyzr_util;
using namespace yzrilyzr_simplesynth;
void AmpRatioMixer::onRegisterParam() { RegisterUtil::registerParamNormal11(*this, "Ratio", &ratio); }
String AmpRatioMixer::toString() const { return StringFormat::object2string("AmpRatioMixer", a, b, ratio); }
