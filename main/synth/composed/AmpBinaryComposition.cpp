#include "synth/composed/AmpBinaryComposition.h"

#include "lang/Exception.h"
#include "lang/StringFormat.hpp"

using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;

void AmpBinaryComposition::onRegisterParam() {
    RegisterUtil::registerParamSrc(*this, "A", &a);
    RegisterUtil::registerParamSrc(*this, "B", &b);
}
AmpBinaryComposition::AmpBinaryComposition(NoteProcPtr a1, NoteProcPtr b1) {
    this->a = a1;
    this->b = b1;
}
String AmpBinaryComposition::toString() const { return StringFormat::format("AmpBinaryComposition(%s,%s)", a, b); }
void AmpBinaryComposition::init(ChannelConfig &cfg) {
    if (a == nullptr) throw NullPointerException("a == null");
    if (b == nullptr) throw NullPointerException("b == null");
    a->init(cfg);
    b->init(cfg);
}
void AmpBinaryComposition::cc(ChannelConfig &cfg, ChannelControl &cc) {
    a->cc(cfg, cc);
    b->cc(cfg, cc);
}
void AmpBinaryComposition::visitNode(ClassRegister *parent, const NodeVisitor<ClassRegister *> &v) {
    if (v(parent, this)) {
        if (a != nullptr) a->visitNode(this, v);
        if (b != nullptr) b->visitNode(this, v);
    }
}
