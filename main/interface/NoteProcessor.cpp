#include "NoteProcessor.h"

#include "dsp/DSP.h"
#include "events/Note.h"

using namespace yzrilyzr_array;
using namespace yzrilyzr_util;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;

namespace yzrilyzr_util {
namespace RegisterUtil {
void registerParamPhaseSrc(ClassRegister& reg, const String& name, u_sp<PhaseSrc>* value) { reg.registerParam(name, ParamType::PhaseSrc, value, nullptr, nullptr); }

void registerParamSrc(ClassRegister& reg, const String& name, NoteProcPtr* value) { reg.registerParam(name, ParamType::NoteSrc, value, nullptr, nullptr); }

void registerParamOscSrc(ClassRegister& reg, const String& name, u_sp<Osc>* value) { reg.registerParam(name, ParamType::OscSrc, value, nullptr, nullptr); }

void registerParamSampleData(ClassRegister& reg, const String& name, u_sp<SampleProvider>* value) { reg.registerParam(name, ParamType::SampleData, value, nullptr, nullptr); }
}  // namespace RegisterUtil
}  // namespace yzrilyzr_util
String NoteProcessor::toString() const { return "NoteProcessor"; }
