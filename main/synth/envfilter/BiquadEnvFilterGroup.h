#pragma once
#include <vector>

#include "SimpleSynth.h"
#include "SynthUtil.h"
#include "dsp/DSPGroup.h"
#include "dsp/FilterPassType.h"
#include "events/NoteData.hpp"
#include "synth/composed/AmpUnaryComposition.h"
#include "synth/util/AmplitudeSources.h"

namespace yzrilyzr_simplesynth {
struct BiquadEnvFilterGroupConfig {
    yzrilyzr_dsp::FilterPassType type;  // 类型
    NoteProcPtr freqEnv;                // 频率包络
    NoteProcPtr qEnv;                   // Q包络
    NoteProcPtr gainEnv;                // 增益包络
};
EBCLASS(BiquadEnvFilterGroupArgBuilder) {
    std::vector<BiquadEnvFilterGroupConfig> filtersCfg;

   public:
    BiquadEnvFilterGroupArgBuilder() = default;
    BiquadEnvFilterGroupArgBuilder& add(yzrilyzr_dsp::FilterPassType t, NoteProcPtr freq, NoteProcPtr q, NoteProcPtr gain) {
        filtersCfg.push_back({t, freq, q, gain});
        return *this;
    }

    BiquadEnvFilterGroupArgBuilder& add(yzrilyzr_dsp::FilterPassType t, NoteProcPtr freq, double q, double gain) {
        filtersCfg.push_back({t, freq, ConstAmp(q), ConstAmp(gain)});
        return *this;
    }

    BiquadEnvFilterGroupArgBuilder& add(yzrilyzr_dsp::FilterPassType t, double freq, double q, double gain) {
        filtersCfg.push_back({t, ConstAmp(freq), ConstAmp(q), ConstAmp(gain)});
        return *this;
    }
    std::vector<BiquadEnvFilterGroupConfig> build() const { return filtersCfg; }
};
struct BiquadEnvFilterChange {
    double freq = 0;
    double q = 0;
    double gain = 0;
};
EBCLASS(BiquadEnvFilterGroupKeyData) {
   public:
    u_sp<yzrilyzr_dsp::DSPGroup> filters;
    std::vector<BiquadEnvFilterChange> changes;
};
ECLASS(BiquadEnvFilterGroup, public AmpUnaryComposition, NoteData<BiquadEnvFilterGroupKeyData>) {
   private:
    std::vector<BiquadEnvFilterGroupConfig> filtersCfg;
    int type;

   public:
    BiquadEnvFilterGroup();
    BiquadEnvFilterGroup(NoteProcPtr src, int type, std::vector<BiquadEnvFilterGroupConfig> filtersCfg);
    void init(ChannelConfig & cfg) override;
    u_sample getAmp(const Note& note) const override;
    NoteProcPtr clone() const override;
    BiquadEnvFilterGroupKeyData* init(BiquadEnvFilterGroupKeyData * data, const Note& note) const override;
    yzrilyzr_lang::String toString() const override;
    void onRegisterParam() override;
    void visitNode(yzrilyzr_util::ClassRegister * parent, const yzrilyzr_util::NodeVisitor<yzrilyzr_util::ClassRegister*>& v) override;
    U_CLASS_INFO(BiquadEnvFilterGroup);
};
}  // namespace yzrilyzr_simplesynth