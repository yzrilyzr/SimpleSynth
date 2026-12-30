//------------------------------------------------------------------------
// Copyright(c) 2026 yzrilyzr.
//------------------------------------------------------------------------

#include "SWSWavetable.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "dsp/InterpolateFunction.h"

namespace SWS {

namespace {
constexpr int kFrames = 128;
constexpr int kSize = 1024;  // power of two -> fast harmonic indexing
constexpr int kHarmonics = 40;
constexpr double kPi = 3.14159265358979323846;

double gSin[kSize];
bool gSinReady = false;

void ensureSinTable() {
    if (gSinReady) return;
    for (int i = 0; i < kSize; i++) {
        gSin[i] = std::sin(2.0 * kPi * static_cast<double>(i) / static_cast<double>(kSize));
    }
    gSinReady = true;
}

double harmonicCoeff(int table, int k, float m) {
    const double invk = 1.0 / static_cast<double>(k);
    const bool odd = (k & 1) != 0;
    const double sign = odd ? 1.0 : -1.0;
    switch (table) {
        case 0: {  // Basic Shapes: sine -> triangle -> saw -> square
            const double tri = odd ? (8.0 / (kPi * kPi)) * sign / (k * k) : 0.0;
            const double saw = odd ? invk : -invk;
            const double sqr = odd ? (4.0 / kPi) * invk : 0.0;
            if (m < 1.0f / 3.0f) {
                double t = m * 3.0;
                return (1.0 - t) * (k == 1 ? 1.0 : 0.0) + t * tri;
            }
            if (m < 2.0f / 3.0f) {
                double t = (m - 1.0f / 3.0f) * 3.0;
                return (1.0 - t) * tri + t * saw;
            }
            double t = (m - 2.0f / 3.0f) * 3.0;
            return (1.0 - t) * saw + t * sqr;
        }
        case 1:  // Harmonic: moving spectral tilt
            return invk * (0.55 + 0.45 * std::cos((k - 1) * (0.35 + m * 1.4)));
        case 2: {  // Spectral: sweeping formant peak
            double center = 2.0 + m * 24.0;
            double width = 1.5 + m * 8.0;
            double d = (k - center) / width;
            return std::exp(-d * d) + 0.16 * invk;
        }
        case 3: {  // Formant: three moving vowel formants
            double f1 = 3.0 + m * 2.0, f2 = 9.0 + m * 5.0, f3 = 17.0 + m * 7.0;
            auto peak = [k](double f) {
                double d = (k - f) / 1.6;
                return std::exp(-d * d);
            };
            return 1.0 * peak(f1) + 0.55 * peak(f2) + 0.3 * peak(f3) + 0.12 * invk;
        }
        case 4:  // Vocal: formants + strong odd harmonics
            return invk * (odd ? 1.0 : 0.35) * (0.7 + 0.5 * std::exp(-std::pow((k - (4 + m * 14)) / 5.0, 2)));
        case 5:  // Digital: stepped, inharmonic partials
            return invk * ((k % 3 == 0) ? (1.0 + m) : 0.25) * (odd ? 1.0 : 0.4);
        case 6: {  // Metallic: inharmonic bell ratios
            static const double ratios[] = {1.0, 1.62, 2.31, 3.17, 4.21, 5.43, 7.11};
            double v = 0.0;
            for (double r : ratios) {
                double d = (k - r * (1.0 + m * 0.08)) / 0.9;
                v += std::exp(-d * d) / r;
            }
            return v;
        }
        case 7:  // Strings: bright saw with increasing damping
            return ((k & 1) ? invk : -invk) * std::exp(-k * (0.015 + m * 0.11));
        case 8:  // Brass: saw with a moving brightness bump
            return ((k & 1) ? invk : -invk) * (0.6 + 0.8 * std::exp(-std::pow((k - (2 + m * 12)) / 4.0, 2)));
        case 9:  // Pad: triangle plus slowly detuned partials
            return (odd ? (8.0 / (kPi * kPi)) * sign / (k * k) : 0.0) + 0.22 * invk * std::exp(-k * 0.03) * std::cos(k * m * 0.8);
        case 10: {  // Bell: inharmonic partials that decay with morph
            static const double ratios[] = {1.0, 2.76, 5.4, 8.93, 13.34};
            double v = 0.0;
            for (double r : ratios) {
                double d = (k - r) / 0.8;
                v += std::exp(-d * d) / r;
            }
            return v * (1.0 - 0.55 * m);
        }
        case 11:  // Pluck: rapidly decaying harmonics
            return ((k & 1) ? invk : -invk) * std::exp(-k * (0.08 + m * 0.5));
        case 12:  // Bass: odd harmonics with a little even grit
            return (odd ? invk : 0.25 * invk * invk) * (1.0 + m * 0.2);
        case 13:  // Drive: saw with harmonics emphasised by morph
            return ((k & 1) ? invk : -invk) * std::min(3.0, 0.6 + m * k * 0.09);
        case 15:  // Warm: triangle + growing even harmonics
            return (odd ? (8.0 / (kPi * kPi)) * sign / (k * k) : 0.0) + (odd ? 0.0 : m * 0.32 * invk);
        case 14:  // Noise: filled with filtered noise below
        default:
            return 0.0;
    }
}
}  // namespace

Wavetable::Wavetable(yzrilyzr_lang::String name_, int frames_, int size_) : name(name_), frames(frames_), size(size_) {
    ensureSinTable();
    data.resize(static_cast<size_t>(frames));

    int table = 0;
    for (int i = 0; i < kWavetableCount; i++) {
        if (name_ == kWavetableNames[i]) {
            table = i;
            break;
        }
    }

    uint32_t rng = 0x9e3779b9u ^ (static_cast<uint32_t>(table) * 2654435761u);
    for (int f = 0; f < frames; f++) {
        float m = static_cast<float>(f) / static_cast<float>(frames - 1);
        yzrilyzr_array::SampleArray& arr = data[static_cast<size_t>(f)];
        arr = yzrilyzr_array::SampleArray(static_cast<u_index>(size));

        if (table == 14) {  // Noise: morph the cutoff of filtered white noise
            double lp = 0.0;
            double cutoff = 0.05 + 0.92 * m;
            for (int i = 0; i < size; i++) {
                rng ^= rng << 13;
                rng ^= rng >> 17;
                rng ^= rng << 5;
                double white = static_cast<int32_t>(rng) / 2147483648.0;
                lp += cutoff * (white - lp);
                arr[static_cast<u_index>(i)] = static_cast<u_sample>(lp * 1.6);
            }
        } else {
            for (int k = 1; k <= kHarmonics; k++) {
                double c = harmonicCoeff(table, k, m);
                if (std::fabs(c) < 1e-7) continue;
                for (int i = 0; i < size; i++) {
                    arr[static_cast<u_index>(i)] += static_cast<u_sample>(c * gSin[(k * i) & (kSize - 1)]);
                }
            }
        }

        // normalise each frame to a safe peak
        double peak = 0.0;
        for (int i = 0; i < size; i++) {
            peak = std::max(peak, std::fabs(static_cast<double>(arr[static_cast<u_index>(i)])));
        }
        if (peak > 1e-6) {
            double scale = 0.92 / peak;
            for (int i = 0; i < size; i++) {
                arr[static_cast<u_index>(i)] = static_cast<u_sample>(arr[static_cast<u_index>(i)] * scale);
            }
        }
    }
}

u_sample Wavetable::sample(int frame, u_index index) const {
    const yzrilyzr_array::SampleArray& arr = data[static_cast<size_t>(std::max(0, std::min(frames - 1, frame)))];
    return arr[((index % static_cast<u_index>(size)) + static_cast<u_index>(size)) % static_cast<u_index>(size)];
}

u_sample Wavetable::get(u_phase phase, u_phase position) const {
    double fp = std::max(0.0, std::min(1.0, position)) * static_cast<double>(frames - 1);
    int f0 = static_cast<int>(fp);
    int f1 = std::min(f0 + 1, frames - 1);
    double tf = fp - f0;

    double index = (phase - std::floor(phase)) * static_cast<double>(size);
    u_index i = static_cast<u_index>(index);
    u_sample a = yzrilyzr_dsp::InterpolateFunction::cubicSpline(static_cast<u_sample>(index), i, sample(f0, i - 1), sample(f0, i), sample(f0, i + 1), sample(f0, i + 2));
    u_sample b = yzrilyzr_dsp::InterpolateFunction::cubicSpline(static_cast<u_sample>(index), i, sample(f1, i - 1), sample(f1, i), sample(f1, i + 1), sample(f1, i + 2));
    return a + (b - a) * static_cast<u_sample>(tf);
}

MorphWavetableProvider::MorphWavetableProvider(int t) : table(t) { length = WavetableBank::instance().get(table).size; }

void MorphWavetableProvider::setMorph(int t, u_phase p) {
    table = std::max(0, std::min(kWavetableCount - 1, t));
    position = std::max(0.0, std::min(1.0, p));
}

u_sample MorphWavetableProvider::operator[](u_index index) const {
    const Wavetable& wt = WavetableBank::instance().get(table);
    index &= static_cast<u_index>(wt.size - 1);  // size is a power of two
    double fp = position * static_cast<double>(wt.frames - 1);
    int f0 = static_cast<int>(fp);
    int f1 = std::min(f0 + 1, wt.frames - 1);
    float t = static_cast<float>(fp - f0);
    u_sample s0 = wt.data[static_cast<size_t>(f0)][index];
    u_sample s1 = wt.data[static_cast<size_t>(f1)][index];
    return s0 + (s1 - s0) * t;
}

WavetableBank::WavetableBank() {
    for (int i = 0; i < kWavetableCount; i++) {
        tables.emplace_back(mksp<Wavetable>(kWavetableNames[i], kFrames, kSize));
    }
}

WavetableBank& WavetableBank::instance() {
    static WavetableBank bank;
    return bank;
}

const Wavetable& WavetableBank::get(int index) const {
    int i = std::max(0, std::min(kWavetableCount - 1, index));
    return *tables[static_cast<size_t>(i)];
}

}  // namespace SWS
