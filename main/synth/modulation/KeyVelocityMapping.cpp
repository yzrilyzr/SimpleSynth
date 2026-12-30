#include "KeyVelocityMapping.h"

#include "events/Note.h"
#include "interpolator/Interpolator.h"
using namespace yzrilyzr_lang;
using namespace yzrilyzr_util;
using namespace yzrilyzr_simplesynth;
KeyVelocityMapping::KeyVelocityMapping() : NoteModulation(nullptr) {}
KeyVelocityMapping::KeyVelocityMapping(NoteProcPtr a, u_sp<yzrilyzr_interpolator::Interpolator> curve) : NoteModulation(a), curve(curve) {}
void KeyVelocityMapping::onRegisterParam() { registerParamInterpolator("Curve", &curve); }
void KeyVelocityMapping::applyMod(Note& note) const { note.velocitySynth = curve->y(note.velocitySynth); }
String KeyVelocityMapping::toString() const { return StringFormat::format("KeyVelocityMapping(%s,%.2f,%.2f)", a, curve); }
