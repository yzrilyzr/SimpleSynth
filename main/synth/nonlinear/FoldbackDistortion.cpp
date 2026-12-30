#include "FoldbackDistortion.h"

#include "events/Note.h"
#include "lang/Math.h"
#include "yzrutil.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
FoldbackDistortion::FoldbackDistortion(NoteProcPtr a, double inputGain, double threshold, double foldRatio, double outputGain) : AmpUnaryComposition(a) {
    this->inputGain = Math::abs(inputGain);
    this->threshold = Math::abs(threshold);
    this->foldRatio = Math::abs(foldRatio);
    this->outputGain = Math::abs(outputGain);
}

FoldbackDistortion::FoldbackDistortion() : FoldbackDistortion(nullptr, 3.0, 0.6, 0.8,
                                                              0.7) {  // 默认：强输入增益+中等折叠
    static double gainMin = 0.1, gainMax = 10.0;
    static double thresholdMin = 0.1, thresholdMax = 1.0;
    static double ratioMin = 0.1,
                  ratioMax = 1.0;  // 折叠比率：0.1（弱折叠）~1（强折叠）
    registerParam("InputGain", ParamType::Double, &inputGain, &gainMin, &gainMax);
    registerParam("Threshold", ParamType::Double, &threshold, &thresholdMin, &thresholdMax);
    registerParam("FoldRatio", ParamType::Double, &foldRatio, &ratioMin, &ratioMax);
    registerParam("OutputGain", ParamType::Double, &outputGain, &gainMin, &gainMax);
}

u_sample FoldbackDistortion::getAmp(const Note& note) const {
    u_sample input = inputGain * a->getAmp(note);
    double in = static_cast<double>(input);
    double folded;

    if (Math::abs(in) <= threshold) {
        folded = in;  // 低于阈值：无失真
    } else {
        // 折叠算法：超阈值部分 = 阈值 - (超阈值量 * 折叠比率)，保持符号
        double excess = Math::abs(in) - threshold;
        folded = (in > 0) ? (threshold - excess * foldRatio) : (-threshold + excess * foldRatio);
        // 二次折叠（若折叠后仍超阈值，递归处理）
        if (Math::abs(folded) > threshold) {
            excess = Math::abs(folded) - threshold;
            folded = (folded > 0) ? (threshold - excess * foldRatio) : (-threshold + excess * foldRatio);
        }
    }

    return static_cast<u_sample>(folded * outputGain);
}

NoteProcPtr FoldbackDistortion::clone() const { return mksp<FoldbackDistortion>(a->clone(), inputGain, threshold, foldRatio, outputGain); }

String FoldbackDistortion::toString() const { return StringFormat::object2string("FoldbackDistortion", a, inputGain, threshold, foldRatio, outputGain); }
