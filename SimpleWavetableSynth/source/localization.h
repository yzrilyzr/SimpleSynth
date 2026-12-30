//------------------------------------------------------------------------
// GENERATED FILE - do not edit. Run tools/generate.py to regenerate.
//------------------------------------------------------------------------
#pragma once
#include "parameters.h"

namespace SWS {
enum class Lang { EN = 0, ZH = 1 };
Lang detectLang();
const ParamDef* paramDefs(Lang lang);
const char* const* presetNames(Lang lang);
const char* const* pageNames(Lang lang);
}  // namespace SWS
