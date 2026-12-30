#include "Meantone.h"

#include <lang/Math.h>

using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_lang;

// 四分之一逗点中庸全律的五度缩减量
static constexpr double kFifthRatio = 1.4953487812212205;

// 每个音级基于C通过五度相生计算
static constexpr int kFifths[12] = {0, -5, 2, -3, 4, -1, 6, 1, -4, 3, -2, 5};

static double calculateRatio(int degree) {
    double ratio = Math::pow(kFifthRatio, kFifths[degree]);

    while (ratio >= 2.0) ratio /= 2.0;
    while (ratio < 1.0) ratio *= 2.0;

    return ratio;
}

Meantone::Meantone() { setMasterTuning(440.0); }

Meantone::Meantone(u_freq baseFreq) : baseFreq(baseFreq) { generateNoteFrequencyTable(); }

void Meantone::setMasterTuning(u_freq frequencyA4) {
    // A4 = ID 69 => octave = 5, degree = 9
    baseFreq = frequencyA4 / (Math::pow(2.0, 5) * calculateRatio(9));
    generateNoteFrequencyTable();
}

void Meantone::generateNoteFrequencyTable() {
    for (s_note_id id = 0; id < CHANNEL_MAX_NOTE_ID; ++id) {
        const int octave = static_cast<int>(id) / 12;
        const int degree = static_cast<int>(id) % 12;
        noteFrequencies[id] = baseFreq * Math::pow(2.0, octave) * calculateRatio(degree);
    }
}

u_sp<NoteTuning> Meantone::newInstance() const { return mksp<Meantone>(baseFreq); }