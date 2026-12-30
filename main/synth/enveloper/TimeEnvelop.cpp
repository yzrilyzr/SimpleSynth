#include "TimeEnvelop.h"

#include "dsp/DSP.h"

using namespace yzrilyzr_util;

using namespace yzrilyzr_simplesynth;
void TimeEnvelop::onRegisterParam() { RegisterUtil::registerParamTimeMs(*this, "Time(ms)", &duration); }
void TimeEnvelop::visitNode(ClassRegister* parent, const NodeVisitor<ClassRegister*>& v) {
    if (v(parent, this)) {
        if (curve != nullptr) curve->visitNode(this, v);
    }
}
NoteProcPtr TimeEnvelop::clone() const { return mksp<TimeEnvelop>(duration, curve, inv); }