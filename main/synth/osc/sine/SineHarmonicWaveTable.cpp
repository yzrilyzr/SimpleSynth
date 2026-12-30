#include "SineHarmonicWaveTable.h"

#include "array/Arrays.h"
#include "dsp/FastSin.h"
#include "events/Note.h"
#include "interpolator/LineInterpolator.h"
#include "lang/Exception.h"

using namespace yzrilyzr_array;
using namespace yzrilyzr_interpolator;
using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_simplesynth;
SineHarmonicWaveTable::~SineHarmonicWaveTable() {}
SineHarmonicWaveTable::SineHarmonicWaveTable(const Array<DoubleArray>& aa) {
    this->aa = aa;
    this->interpolator = mksp<LineInterpolator>();
}
DoubleArray SineHarmonicWaveTable::dBToAmp(double gain, const DoubleArray& line) {
    DoubleArray ampArr = Arrays::copyOf(line, line.length);
    for (u_index i = 3; i < line.length; i++) {
        ampArr[i] = gain * pow(10, line[i] / 20.0);
    }
    return ampArr;
}
u_sample SineHarmonicWaveTable::getAmp(const Note& note) const { return a(note, note.phaseSynth * Math::TAU) * note.velocitySynth; }
u_sample SineHarmonicWaveTable::a(const Note& note, double x) const {
    u_sample y = 0;
    for (u_index harmonicOrder = 0; harmonicOrder < aa.length; harmonicOrder++) {
        auto& ampLine = aa[harmonicOrder];
        y += getInterpolation(note, ampLine) * fast_sin(x * (harmonicOrder + 1.0), harmonicOrder);
    }
    return y;
}
static double getIDByFreq(double frequency) { return 12.0 * yzrilyzr_lang::Math::log(frequency / 8.175798915643707333) / log(2); }
double SineHarmonicWaveTable::getInterpolation(const Note& note, const DoubleArray& ampLine) const {
    if (ampLine.length == 1) return ampLine[0];
    if (ampLine.length < 5) throw Exception("WaveTable err");
    u_index points = ampLine.length - 3;
    double id1 = getIDByFreq(ampLine[1]);
    double id2 = getIDByFreq(ampLine[2]);
    double xAtAllRange = (static_cast<s_note_id>(note.id) - id1) / (id2 - id1);
    if (xAtAllRange < 0 || xAtAllRange > 1) return 0;  // 超出范围
    int32_t index = (int32_t)((points - 1) * xAtAllRange);
    if (index < 0 || index + 4 >= ampLine.length) {
        throw Exception();
    }
    double y1 = ampLine[index + 3];
    double y2 = ampLine[index + 4];
    double delta = y2 - y1;
    double xWidthBetweenPoints = 1.0f / points;
    double interpolationX = (xAtAllRange - index * xWidthBetweenPoints) / xWidthBetweenPoints;
    return y1 + delta * interpolator->y(interpolationX);
}
yzrilyzr_lang::String SineHarmonicWaveTable::toString() const { return yzrilyzr_lang::StringFormat::object2string("SineHarmonicWaveTable", aa); }
NoteProcPtr SineHarmonicWaveTable::clone() const { return mksp<SineHarmonicWaveTable>(aa); }