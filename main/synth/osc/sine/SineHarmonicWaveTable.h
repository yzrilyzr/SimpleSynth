#pragma once
#include "array/Array.hpp"
#include "events/Note.h"
#include "interface/NoteProcessor.h"
#include "interpolator/Interpolator.h"

namespace yzrilyzr_simplesynth {
/**
 * n次谐波表
 * [谐波次数][谐波振幅vs频率曲线(插值点)]
 * 谐波振幅vs频率曲线(插值点)：
 * length==1, index 0为该谐波的振幅
 * length>=5, index 0为起始相位, 1起始频率, 2终止频率, 3~length-1为曲线(至少两个点)
 */
ECLASS(SineHarmonicWaveTable, public NoteProcessor) {
   private:
    yzrilyzr_array::Array<yzrilyzr_array::DoubleArray> aa;
    u_sp<yzrilyzr_interpolator::Interpolator> interpolator;

   public:
    ~SineHarmonicWaveTable();
    SineHarmonicWaveTable(const yzrilyzr_array::Array<yzrilyzr_array::DoubleArray> &aa);
    /**
     * 分贝转倍数
     * line[i]为分贝数（相对于1）
     */
    static yzrilyzr_array::DoubleArray dBToAmp(double gain, const yzrilyzr_array::DoubleArray &line);
    u_sample getAmp(const Note &note) const override;
    NoteProcPtr clone() const override;
   private:
    u_sample a(const Note &note, double x) const;
    double getInterpolation(const Note &note, const yzrilyzr_array::DoubleArray &ampLine) const;
    yzrilyzr_lang::String toString() const override;
};
}  // namespace yzrilyzr_simplesynth