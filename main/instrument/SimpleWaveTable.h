#pragma once
#include "array/SampleProvider.h"

namespace yzrilyzr_simplesynth {
EBCLASS(SimpleWaveTable) {
   public:
    static u_sp<yzrilyzr_array::SampleProvider> Piano_Wave;
};
}  // namespace yzrilyzr_simplesynth