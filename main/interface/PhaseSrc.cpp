#include "interface/PhaseSrc.h"

#include "NoteProcessor.h"
#include "util/ClassRegister.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
void PhaseSrc::registerParamPhaseSrc(const String& name, u_sp<PhaseSrc>* value) { registerParam(name, ParamType::PhaseSrc, value, nullptr, nullptr); }
