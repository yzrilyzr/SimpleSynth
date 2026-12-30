/**
 * 默认简单音色，开箱即用
 * 不喜欢的话，可以直接删掉，没有任何影响(～￣▽￣)～
 */

#include "SimpleMIDIInstrument.h"

#include "SimpleDrumSet.h"
#include "dsp/Chorus.h"
#include "dsp/DSPGroupBuilder.h"
#include "dsp/Delayer.h"
#include "interpolator/GraphInterpolator.h"
#include "synth/enveloper/MultiStageEnvelope.h"
#include "synth/enveloper/TimeEnvelop.h"
#include "synth/envfilter/BiquadEnvFilterGroup.h"
#include "synth/modulation/ArpeggiatorMod.h"
#include "synth/modulation/FreqModAmp.h"
#include "synth/modulation/Matrix6x6Modulation.h"
#include "synth/modulation/RandomWalkMod.h"
#include "synth/modulation/SimpleDrumAmp.h"
#include "synth/osc/noise/NoiseSrc.h"
#include "synth/osc/pulse/CymbalOsc.h"
#include "synth/osc/pulse/Pulse.h"
#include "synth/osc/pulse/SawWave.h"
#include "synth/osc/pulse/SquareWave.h"
#include "synth/osc/pulse/TriWave.h"
#include "synth/osc/sine/SineHarmonicWaveTable.h"
#include "synth/osc/sine/SineWave.h"
#include "synth/osc/sine/SineWaveTable.h"
#include "synth/performance/ArpeggiatorTrigger.h"
#include "synth/physic/BowedString.h"
#include "synth/physic/KarplusStrongSrc.h"
#include "synth/physic/PianoSrc.h"
#include "synth/physic/Sitar.h"
#include "synth/physic/TwoStringResonator.h"
#include "synth/set/NearestAmpSet.h"
#include "synth/util/AmpBuilder.h"
#include "synth/util/AmplitudeSources.h"
#include "synth/util/EnvUtil.h"
#include "synth/util/NoteVolBalance.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_interpolator;
using namespace yzrilyzr_array;

using namespace yzrilyzr_simplesynth;
u_sp<SineWaveTable> getAHarmonic() {
    return mksp<SineWaveTable>(1, Array<SineWTArg>({SineWTArg{1, 0.0066f}, SineWTArg{2, 0.1894f}, SineWTArg{3, 0.1407f}, SineWTArg{4, 0.1355f}, SineWTArg{5, 0.0309f}, SineWTArg{6, 0.01f},
                                                    SineWTArg{7, 0.0113f}, SineWTArg{8, 0.0214f}, SineWTArg{9, 0.0222f}, SineWTArg{10, 0.018f}, SineWTArg{11, 0.0184f}, SineWTArg{12, 0.0121f}}));
}
u_sp<SineHarmonicWaveTable> getAHarmonicWaveTable() {
    return mksp<SineHarmonicWaveTable>(Array<DoubleArray>({SineHarmonicWaveTable::dBToAmp(4, DoubleArray({0, 261, 2051, -25.7f, -26.2f, -21.7f, -21.2f, -15.6f, -07.6f})),
                                                           SineHarmonicWaveTable::dBToAmp(4, DoubleArray({0, 261, 2051, -33.4f, -31.7f, -19.6f, -26.8f, -35.4f, -49.6f})),
                                                           SineHarmonicWaveTable::dBToAmp(4, DoubleArray({0, 261, 2051, -34.3f, -22.3f, -15.4f, -39.5f, -48.3f, -45.2f})),
                                                           SineHarmonicWaveTable::dBToAmp(4, DoubleArray({0, 261, 2051, -25.5f, -23.4f, -36.6f, -56.8f, -42.7f, -58.3f})),
                                                           SineHarmonicWaveTable::dBToAmp(4, DoubleArray({0, 261, 2051, -25.7f, -36.2f, -45.8f, -39.7f, -48.8f, -58.6f})),
                                                           SineHarmonicWaveTable::dBToAmp(4, DoubleArray({0, 261, 2051, -31.2f, -41.1f, -53.8f, -53.1f, -57.9f, -65.9f})),
                                                           SineHarmonicWaveTable::dBToAmp(4, DoubleArray({0, 261, 2051, -37.2f, -51.5f, -40.4f, -55.4f, -63.1f, -61.0f})),
                                                           SineHarmonicWaveTable::dBToAmp(4, DoubleArray({0, 261, 2051, -51.4f, -50.8f, -48.2f, -61.4f, -61.4f, -57.1f}))}));
}
u_sp<PianoSrc> acoustic_grand_piano() {
    u_sp<PianoSrc> sp = mksp<PianoSrc>();
    auto& sb = sp->soundboardParameters;
    sb.eq1 = 200;
    sb.eq2 = 500;
    sb.eq3 = 3000;
    sb.eq4 = 5000;
    sb.eq5 = 8000;
    sb.c1 = 1.0;
    sb.c3 = 1000;
    GraphInterpolator vol(DoubleArray({
        //
        36, 1,   //
        48, 1,   //
        60, 1,   //
        66, 2,   //
        72, 3,   //
        78, 4,   //
        83, 4,   //
        96, 18,  //
        120, 40  //
    }));
    GraphInterpolator pos(DoubleArray({
        //
        36, 0.3,   //
        48, 0.4,   //
        60, 0.3,   //
        72, 0.2,   //
        84, 0.1,   //
        120, 0.05  //
    }));
    GraphInterpolator weight(DoubleArray({
        //
        36,  8,  //
        42,  5,  //
        48,  4,  //
        54,  6,  //
        60,  5,  //
        72,  3,  //
        78,  3,  //
        84,  3,  //
        90,  2,  //
        120, 2   //
    }));
    GraphInterpolator detune(DoubleArray({
        //
        0, 0.00015,    // 低音区更小的detune
        36, 0.00015,   // 低音区
        48, 0.00020,   // 低音到中音过渡
        60, 0.00040,   // 中音区
        72, 0.00080,   // 中音到高音过渡
        84, 0.00120,   // 高音区
        96, 0.00180,   // 高音区
        108, 0.00200,  // 极高音区
        128, 0.00250   // 极高音区
    }));
    for (u_index i = 0; i < CHANNEL_MAX_NOTE_ID; i++) {
        auto& kp = sp->keyParams[i];
        kp.noteID = i;
        kp.minr = 0.34;
        kp.maxr = 2;
        kp.minL = 0.07;
        kp.maxL = 1.39;
        kp.hammer_type = 2;
        kp.weight = weight.y(i) * 3;
        kp.ampLl = -4;
        kp.ampLr = 4;
        kp.amprl = 4;
        kp.amprr = 8;
        kp.mult_density_string = 1;
        kp.mult_modulus_string = 1;
        kp.mult_impedance_bridge = 1;
        kp.mult_impedance_hammer = 0;
        kp.mult_mass_hammer = 1;
        kp.mult_force_hammer = 1;
        kp.mult_hysteresis_hammer = 1;
        kp.mult_stiffness_exponent_hammer = 1;
        kp.position_hammer = pos.y(i);
        kp.mult_loss_filter = 1;
        kp.detune = detune.y(i);
        kp.mult_radius_core_string = 1;
        kp.outputVolume = vol.y(i) * 25;
    }
    return sp;
}
u_sp<PianoSrc> bright_acoustic_piano() {
    u_sp<PianoSrc> sp = mksp<PianoSrc>();
    auto& sb = sp->soundboardParameters;
    sb.eq1 = 200;
    sb.eq2 = 500;
    sb.eq3 = 3000;
    sb.eq4 = 5000;
    sb.eq5 = 8000;
    sb.c1 = 1.0;
    sb.c3 = 1000;
    GraphInterpolator vol(DoubleArray({
        //
        36, 1,   //
        48, 1,   //
        60, 1,   //
        66, 2,   //
        72, 3,   //
        78, 4,   //
        83, 4,   //
        96, 18,  //
        120, 40  //
    }));
    GraphInterpolator pos(DoubleArray({
        //
        36, 0.4,   //
        48, 0.4,   //
        60, 0.3,   //
        72, 0.2,   //
        84, 0.1,   //
        120, 0.05  //
    }));
    GraphInterpolator weight(DoubleArray({
        //
        36,  8,  //
        42,  5,  //
        48,  4,  //
        54,  6,  //
        60,  5,  //
        72,  3,  //
        78,  3,  //
        84,  3,  //
        90,  2,  //
        120, 2   //
    }));
    GraphInterpolator detune(DoubleArray({
        //
        0, 0.00015,    // 低音区更小的detune
        36, 0.00015,   // 低音区
        48, 0.00020,   // 低音到中音过渡
        60, 0.00040,   // 中音区
        72, 0.00080,   // 中音到高音过渡
        84, 0.00120,   // 高音区
        96, 0.00180,   // 高音区
        108, 0.00200,  // 极高音区
        128, 0.00250   // 极高音区
    }));
    for (u_index i = 0; i < CHANNEL_MAX_NOTE_ID; i++) {
        auto& kp = sp->keyParams[i];
        kp.noteID = i;
        kp.minr = 0.34;
        kp.maxr = 2;
        kp.minL = 0.07;
        kp.maxL = 1.39;
        kp.hammer_type = 2;
        kp.weight = weight.y(i) * 4;
        kp.ampLl = -4;
        kp.ampLr = 4;
        kp.amprl = 4;
        kp.amprr = 8;
        kp.mult_density_string = 1;
        kp.mult_modulus_string = 1;
        kp.mult_impedance_bridge = 1;
        kp.mult_impedance_hammer = 0;
        kp.mult_mass_hammer = 1.1;
        kp.mult_force_hammer = 1.1;
        kp.mult_hysteresis_hammer = 1;
        kp.mult_stiffness_exponent_hammer = 1.1;
        kp.position_hammer = pos.y(i);
        kp.mult_loss_filter = 1;
        kp.detune = detune.y(i);
        kp.mult_radius_core_string = 1;
        kp.outputVolume = vol.y(i) * 15;
    }
    return sp;
}
u_sp<PianoSrc> honky_tonk_piano() {
    u_sp<PianoSrc> sp = mksp<PianoSrc>();
    auto& sb = sp->soundboardParameters;
    sb.eq1 = 200;
    sb.eq2 = 500;
    sb.eq3 = 3000;
    sb.eq4 = 5000;
    sb.eq5 = 8000;
    sb.c1 = 1.0;
    sb.c3 = 1000;
    GraphInterpolator vol(DoubleArray({
        //
        36, 1,   //
        48, 1,   //
        60, 1,   //
        66, 2,   //
        72, 3,   //
        78, 4,   //
        83, 4,   //
        96, 18,  //
        120, 40  //
    }));
    GraphInterpolator pos(DoubleArray({
        //
        36, 0.4,   //
        48, 0.4,   //
        60, 0.3,   //
        72, 0.2,   //
        84, 0.1,   //
        120, 0.05  //
    }));
    GraphInterpolator weight(DoubleArray({
        //
        36,  8,  //
        42,  5,  //
        48,  4,  //
        54,  6,  //
        60,  5,  //
        72,  3,  //
        78,  3,  //
        84,  3,  //
        90,  2,  //
        120, 2   //
    }));
    GraphInterpolator detune(DoubleArray({
        //
        0, 0.003,     // 低音区更小的detune
        36, 0.003,    // 低音区
        48, 0.0040,   // 低音到中音过渡
        60, 0.0050,   // 中音区
        72, 0.0080,   // 中音到高音过渡
        84, 0.0120,   // 高音区
        96, 0.0180,   // 高音区
        108, 0.0200,  // 极高音区
        128, 0.0250   // 极高音区
    }));
    for (u_index i = 0; i < CHANNEL_MAX_NOTE_ID; i++) {
        auto& kp = sp->keyParams[i];
        kp.noteID = i;
        kp.minr = 0.34;
        kp.maxr = 2;
        kp.minL = 0.07;
        kp.maxL = 1.39;
        kp.hammer_type = 2;
        kp.weight = weight.y(i) * 3;
        kp.ampLl = -4;
        kp.ampLr = 4;
        kp.amprl = 4;
        kp.amprr = 8;
        kp.mult_density_string = 1;
        kp.mult_modulus_string = 1;
        kp.mult_impedance_bridge = 1;
        kp.mult_impedance_hammer = 0;
        kp.mult_mass_hammer = 1;
        kp.mult_force_hammer = 1;
        kp.mult_hysteresis_hammer = 1;
        kp.mult_stiffness_exponent_hammer = 1;
        kp.position_hammer = pos.y(i);
        kp.mult_loss_filter = 1;
        kp.detune = detune.y(i);
        kp.mult_radius_core_string = 1;
        kp.outputVolume = vol.y(i) * 15;
    }
    return sp;
}
/**
 * 雨势的慢速起伏（循环区间 3.0s~9.0s），x 单位：秒，y 为包络值
 * 循环终点（SUSTAIN_OR_LOOP_END）的 y 会被 MultiStageEnvelope 强制与循环起点一致，
 * 这里写成同一个值，方便看出循环是连续的
 */
Array<MSEPoint> getRainPattern() {
    return Array<MSEPoint>({
        {0.00f, 0.55f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0},                 // 淡入起点
        {1.20f, 0.90f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0},                 //
        {3.00f, 0.80f, MSEPointType::LOOP_START, MSEPointMode::SMOOTH, 0},              // 循环起点
        {4.40f, 1.00f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.6f},              //
        {5.90f, 0.62f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.6f},              //
        {7.30f, 0.95f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.6f},              //
        {9.00f, 0.80f, MSEPointType::SUSTAIN_OR_LOOP_END, MSEPointMode::SMOOTH, 0.6f},  // 循环终点
        {9.60f, 0.20f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0},                 // note off 后的收尾
        {10.20f, 0.00f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0},                //
    });
}
/**
 * 缠绕的弦包络：手指滑过时，弦上一圈圈的缠绕棱纹让摩擦点时亮时暗
 * 输出 0~1，当带通中心用（52 + 38*env => 约 165Hz ~ 1450Hz）
 */
u_sp<MultiStageEnvelope> getFretWindEnvelope() {
    return mksp<MultiStageEnvelope>(Array<MSEPoint>({
        {0.00f, 0.15f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.5f},
        {0.18f, 1.00f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.5f},
        {0.34f, 0.40f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.5f},
        {0.52f, 0.95f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.5f},
        {0.78f, 0.30f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.5f},
        {1.00f, 0.05f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.5f},
    }));
}
/**
 * 手的加速/减速包络：S 形（慢-快-慢），按下 0.95s 后回到 0
 * 它乘到 freqSynth 上 => 带反馈延迟线的长度在滑动中变长变短（音高滑动）
 */
u_sp<MultiStageEnvelope> getFretHandEnvelope() {
    return mksp<MultiStageEnvelope>(Array<MSEPoint>({
        {0.00f, 0.00f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.5f},
        {0.25f, 1.00f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.5f},
        {0.60f, 0.35f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.5f},
        {0.95f, 0.00f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.5f},
    }));
}
/**
 * 手指蹭缠绕弦的摩擦声（激励）：噪声 + 190Hz 的棱纹调制 + 缠绕包络控制的亮暗
 * 它既给延迟线当激励（KarplusStrong 的 burst），也单独当成持续摩擦的底噪
 * 注意：两处必须各建一个实例，同一个实例挂在两个地方会互相抢相位和状态
 */
NoteProcPtr getFretFriction(u_sample_rate sampleRate, NoteProcPtr windEnv) {
    return AmpBuilder()
        .src(mksp<NoiseSrc>())
        .iir(ButterworthParams{FilterPassType::HIGHPASS, 500, 0, sampleRate, 2})
        .biquadEnv(AmpBuilder().src(52.0).addMul(AmpBuilder().src(38.0).mul(windEnv).build(), 1.0).build(), ConstAmp(2.5), FilterPassType::BANDPASS)
        .am(mksp<SineWave>(), 0.5, 190)
        .mul(0.9)
        .build();
}
/**
 * 电话铃声的音源：大调琶音里的"一个音" = 纯正弦 + 很短的起音 + 短促的衰减
 * 铃声的电子味就来自纯正弦（不要非谐分音，那是真铃的金属味）；
 * 电话味来自 320~3400Hz 的带通和听筒的 1100Hz 共鸣
 * release 必须和衰减一样长：琶音器每 1/6s 会把上一个音 noteOff，
 * release 短了就等于把上一个音硬切掉（之前听起来"截断"就是这个原因）
 */
NoteProcPtr getTelephoneRingTone(u_sample_rate sampleRate) {
    return AmpBuilder()
        .src(mksp<SineWave>())
        .mul(0.55)
        .iir(ButterworthParams{FilterPassType::BANDPASS, 320, 3400.0, sampleRate, 2})
        .biquad(RBJParams{FilterPassType::BELL, 1100, sampleRate, 1.0, 4})
        .build();
}
/**
 * 来电铃的节奏：响 1s（正好一遍"do-mi-so-do-so-mi"大调琶音）+ 静音 2s，循环 3s
 * 琶音器每 1/6s 一个音、6 个音正好 1s，所以响铃段和琶音严格同周期：
 * 响铃段结束时最后一个音已经衰减完，下一遍的第一个音又正好落在门闩关到 0 的位置，
 * 既不会多出半声，也不会把音硬切掉
 *
 * 注意：MultiStageEnvelope 会把循环终点的 y 强制设成循环起点的 y，
 * 所以"静音"必须落在循环起点/终点上（两者都是 0）
 */
Array<MSEPoint> getIncomingRingPattern() {
    return Array<MSEPoint>({
        {0.000f, 1.00f, MSEPointType::DEFAULT, MSEPointMode::HOLD, 0},
        {0.900f, 1.00f, MSEPointType::DEFAULT, MSEPointMode::HOLD, 0},
        {1.000f, 0.00f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0},
        {1.890f, 0.00f, MSEPointType::LOOP_START, MSEPointMode::HOLD, 0},
        {1.900f, 1.00f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0},
        {2.900f, 1.00f, MSEPointType::DEFAULT, MSEPointMode::HOLD, 0},
        {3.000f, 0.00f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0},
        {3.990f, 0.00f, MSEPointType::SUSTAIN_OR_LOOP_END, MSEPointMode::HOLD, 0},
        {4.000f, 0.00f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0},
    });
}
/**
 * 掌声的涨落：人群不是恒定的一片，而是有涨有落（循环区间 0 ~ 3.2s）
 */
Array<MSEPoint> getApplausePattern() {
    return Array<MSEPoint>({
        {0.00f, 0.85f, MSEPointType::LOOP_START, MSEPointMode::SMOOTH, 0.6f},
        {0.55f, 1.00f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.6f},
        {1.30f, 0.72f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.6f},
        {2.05f, 0.98f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.6f},
        {2.60f, 0.66f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.6f},
        {3.20f, 0.85f, MSEPointType::SUSTAIN_OR_LOOP_END, MSEPointMode::SMOOTH, 0.6f},
        {3.70f, 0.30f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.6f},
        {4.20f, 0.00f, MSEPointType::DEFAULT, MSEPointMode::SMOOTH, 0.6f},
    });
}
/**
 * 每一下拍手的响度表（按音符 id 查）：有强有弱才像人群
 * id = 播放的音符 + 琶音器的 offset，所以同一串拍手里每一下的响度都不同
 * 用固定序列而不是 random()，保证每次运行听到的是同一份掌声
 */
std::vector<u_sample> getApplauseVolumes() {
    std::vector<u_sample> vol(CHANNEL_MAX_NOTE_ID);
    uint32_t s = 0x2545F491u;
    for (u_index i = 0; i < CHANNEL_MAX_NOTE_ID; i++) {
        s = s * 1103515245u + 12345u;
        u_sample r = (u_sample)((s >> 17) & 0x7FFFu) / 32767.0;
        vol[i] = (u_sample)(0.25 + 0.75 * r * r);
    }
    return vol;
}
/**
 * 单次拍手：一次"啪"其实是手掌接触后几次极短的微回弹（里面这个高速琶音器敲 3 下）
 * 带通中心由音符 id 决定 => 每一下拍手的音色都不一样（像很多只手在拍）
 */
NoteProcPtr getApplauseClap(u_sample_rate sampleRate) {
    return AmpBuilder()
        .src(mksp<ArpeggiatorTrigger>(
            AmpBuilder().src(mksp<NoiseSrc>()).biquad(RBJParams{FilterPassType::HIGHSHELF, 1500, sampleRate, 0.7, 8}).mul(2.0).ADSR(0.5, 6, 0, false, 3, Pow(5), Pow(3), Pow(5)).build(),
            IntArray{0, 0, 0}, 340.0))
        .biquadEnvID(24, 3.5, FilterPassType::BANDPASS)
        .mul(1.1)
        .ADSR(0.5, 12, 0, false, 5, Pow(5), Pow(2), Pow(5))
        .build();
}
/**
 * 单个雨滴：极短的高频点击，带通中心由音符 id 决定（雨滴有大有小）
 */
NoteProcPtr getRainDrop(u_sample_rate sampleRate) {
    return AmpBuilder()
        .src(mksp<NoiseSrc>())
        .biquadEnvID(33, 6.0, FilterPassType::BANDPASS)
        .biquad(RBJParams{FilterPassType::HIGHSHELF, 6000, sampleRate, 0.7, -8})
        .mul(2.0)
        .ADSR(1, 28, 0, false, 15, Pow(5), Pow(3), Pow(5))
        .build();
}
/**
 * 吹奏的气声（持续的气流噪声）：带通 + 削掉 7k 以上的"嘶嘶"，极快起音后一直保持
 * 木管乐器全靠这一层才不像合成器：长笛/排箫/尺八多，萨克斯少
 * 注意：每次调用都要新建一个实例（噪声源不能挂在两个地方）
 */
NoteProcPtr getWindAir(u_sample_rate sampleRate, double centerHz, double q, double gain, u_time_ms attack) {
    return AmpBuilder()
        .src(mksp<NoiseSrc>())
        .biquad(RBJParams{FilterPassType::BANDPASS, centerHz, sampleRate, q, 0})
        .biquad(RBJParams{FilterPassType::HIGHSHELF, 7000, sampleRate, 0.7, -10})
        .mul(gain)
        .ADSR(attack, 0, 1, true, 60, Pow(2), Pow(2), Pow(2))
        .build();
}
/**
 * 起音瞬间的那口气（chiff）：吹管乐器是先听到一口气、再听到音，
 * 极短的噪声瞬态，中心在乐器的高频区，一下就过去
 * attack/decay 可以拉长：尺八这种"吹响"的过程要的是一口气慢慢起来，不是"啪"一下
 */
NoteProcPtr getWindChiff(u_sample_rate sampleRate, double centerHz, double q, double gain, u_time_ms attack = 1, u_time_ms decay = 40) {
    return AmpBuilder()
        .src(mksp<NoiseSrc>())
        .biquad(RBJParams{FilterPassType::BANDPASS, centerHz, sampleRate, q, 0})
        .biquad(RBJParams{FilterPassType::HIGHSHELF, 7000, sampleRate, 0.7, -6})
        .mul(gain)
        .ADSR(attack, decay, 0, false, 25, Pow(5), Pow(3), Pow(5))
        .build();
}
NoteProcPtr SimpleMIDIInstrument::get(s_bank_id bank, s_program_id program, u_sample_rate sampleRate) {
    switch (program) {
        case MIDIFile::Instruments::PIANO_ACOUSTIC_GRAND_PIANO:
            return acoustic_grand_piano();
        case MIDIFile::Instruments::PIANO_BRIGHT_ACOUSTIC_PIANO:
            return bright_acoustic_piano();
        case MIDIFile::Instruments::PIANO_ELECTRIC_GRAND_PIANO:
            return SynthUtil::getDefault();
        case MIDIFile::Instruments::PIANO_HONKY_TONK_PIANO:
            return honky_tonk_piano();
        case MIDIFile::Instruments::PIANO_ELECTRIC_PIANO_1:
            return AmpBuilder()
                .src(AmpBuilder(mksp<SineWave>())
                         .pm(AmpBuilder(mksp<SineWave>()).freqSrc(NotePhase * 24).ADSR(0, 700, 0, false, 1000, Line(), Pow(5), Pow(2)).build(), 0.05)
                         .ADSR(10, 1500, 0.5, false, 1000, Pow(5), Pow(5), Pow(2))
                         .build())
                .add(AmpBuilder(mksp<SineWave>())
                         .pm(AmpBuilder()
                                 .src(AmpBuilder(mksp<SineWave>()).freqSrc(NotePhase).ADSR(0, 700, 0.43, true, 1000, Line(), Pow(5), Pow(2)).mul(0.22).build())
                                 .add(AmpBuilder(mksp<SineWave>()).freqSrc(NotePhase).ADSR(0, 300, 1, true, 1000, Line(), Pow(5), Pow(2)).mul(-0.62).build())
                                 .build(),
                             1)
                         .ADSR(0, 1000, 0.25, true, 1000, Line(), Pow(5), Pow(2))
                         .build())
                .ADSR(10, 8000, 0.0, false, 500, Pow(5), Pow(5), Pow(2))
                .noteDSP(mksp<Chorus>(1.0, 2.0, 0.5, 0.0))
                .noteDSP(mksp<Delayer>(220, -0.8, 0.05))
                .build();
        case MIDIFile::Instruments::PIANO_ELECTRIC_PIANO_2:
            return AmpBuilder(Matrix6x6ModulationBuilder()  // alg 5
                                  .setOp(0, AmpBuilder(SineW()).ADSR(1, 3000, 0, false, 100, Pow(-5), Pow(2), Pow(2)).build(), 1.0, 0.8, 0.0, 1.0, 0.99)
                                  .setOp(1, AmpBuilder(SineW()).ADSR(1, 300, 0, false, 100, Pow(-5), Pow(4), Pow(2)).build(), 14.0, 0.0, 0.0, 1.0, 0.0)
                                  .setOp(2, AmpBuilder(SineW()).ADSR(1, 7500, 0, false, 100, Pow(-5), Pow(2), Pow(2)).build(), 1.0, 0.0, 0.0, 1.0, 0.99)
                                  .setOp(3, AmpBuilder(SineW()).velMix(0.143).ADSR(1, 5000, 0, false, 100, Pow(-5), Pow(2), Pow(2)).build(), 1.0, 0.0, 0.0, 1.0, 0.0)
                                  .setOp(4, AmpBuilder(SineW()).ADSR(1, 7000, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build(), 1.0, -1.0, 0.0, 1.0, 0.99)
                                  .setOp(5, AmpBuilder(SineW()).velMix(0.143).ADSR(1, 3500, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build(), 1.0, 1.0, 0.0, 1.0, 0.0)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 1, 0, 0.38 * 6)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 3, 2, 0.89 * 3)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 5, 4, 0.79 * 3)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 5, 5, 0.006)
                                  .build())
                .mul(0.3)
                .ADSR(1, 9000, 0, false, 500, Pow(-5), Pow(3), Pow(1))
                .noteDSP(mksp<Chorus>(1.0, 2.0, 0.5, 0.0))
                .noteDSP(mksp<Delayer>(220, -0.8, 0.05))
                .build();
        case MIDIFile::Instruments::PIANO_HARPSICHORD:
            return AmpBuilder()
                .ks(0.85)
                .biquad(RBJParams{FilterPassType::BELL, 200, sampleRate, 0.5, 15.0})
                .biquad(RBJParams{FilterPassType::BELL, 1000, sampleRate, 0.5, -3.0})
                .biquad(RBJParams{FilterPassType::HIGHSHELF, 2000, sampleRate, 1, -3.0})
                .biquadEnvVel(70, 127, 1, LOWPASS)
                .ADSR(5, 5000, 0, false, 100, Pow(-5), Pow(8), Pow(15))
                .build();
        case MIDIFile::Instruments::PIANO_CLAVICHORD:
            return AmpBuilder()
                .ks(0.95)
                .biquad(RBJParams{FilterPassType::BELL, 300, sampleRate, 0.5, 15.0})
                .biquad(RBJParams{FilterPassType::BELL, 1000, sampleRate, 0.5, -3.0})
                .biquadEnvVel(90, 127, 1, LOWPASS)
                .mul(0.5)
                .ADSR(5, 5000, 0, false, 100, Pow(-5), Pow(8), Pow(15))
                .build();

            //=====================================

        case MIDIFile::Instruments::CHROMATIC_PERCUSSION_CELESTA:
            return AmpBuilder().src(mksp<SineWave>()).pm(mksp<SineWave>(), 0.3, 7).ks(0.9).ADSR(10, 5000, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::CHROMATIC_PERCUSSION_GLOCKENSPIEL:
            return AmpBuilder(Matrix6x6ModulationBuilder()
                                  .setOp(0, AmpBuilder(SineW()).ADSR(1, 8281, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build(), 0.9998, 0.0, 0.0, 1.0, 0.84)
                                  .setOp(1, AmpBuilder(SineW()).ADSR(1, 4450, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build(), 6.0, 0.0, 0.0, 1.0, 0.52)
                                  .setOp(2, AmpBuilder(SineW()).ADSR(21, 1600, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build(), 3.0007, 0.0, 0.0, 1.0, 0.63)
                                  .setOp(3, AmpBuilder(SineW()).ADSR(70, 1200, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build(), 12.9989, 0.0, 0.0, 1.0, 0)
                                  .setOp(4, AmpBuilder(SineW()).ADSR(96, 2000, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build(), 4.0, 0.0, 0.0, 1.0, 0.73)
                                  .setOp(5, AmpBuilder(SineW()).ADSR(65, 1400, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build(), 12.0035, 0.0, 0.0, 1.0, 0)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 3, 2, 3.2)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 5, 4, 3.2)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 5, 5, 0.006)
                                  .build())
                .mul(0.5)
                .ADSR(1, 9000, 0, false, 100, Pow(-5), Pow(5), Pow(1))
                .build();
        case MIDIFile::Instruments::CHROMATIC_PERCUSSION_MUSIC_BOX:
            return AmpBuilder().src(mksp<SineWave>()).pm(mksp<SineWave>(), 0.3, 6).addMul(mksp<NoiseSrc>(), 0.1).ks(0.9).ADSR(10, 5000, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::CHROMATIC_PERCUSSION_VIBRAPHONE:
            return AmpBuilder().src(mksp<SineWave>()).pm(mksp<SineWave>(), 0.3, 5).addMul(mksp<NoiseSrc>(), 0.1).ks(0.8).ADSR(10, 5000, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::CHROMATIC_PERCUSSION_MARIMBA:
            return AmpBuilder().src(mksp<SineWave>()).pm(mksp<SineWave>(), 0.2, 5).ks(0.2).ADSR(10, 2000, 0, false, 100, Pow(-5), Pow(7), Pow(5)).build();
        case MIDIFile::Instruments::CHROMATIC_PERCUSSION_XYLOPHONE:
            return AmpBuilder().src(mksp<SineWave>()).pm(mksp<SineWave>(), 0.2, 5).ks(0.15).ADSR(10, 2000, 0, false, 100, Pow(-5), Pow(7), Pow(5)).build();
        case MIDIFile::Instruments::CHROMATIC_PERCUSSION_TUBULAR_BELLS:
            return AmpBuilder(Matrix6x6ModulationBuilder()  // alg 5
                                  .setOp(0, AmpBuilder(SineW()).ADSR(1, 2000, 0, false, 100, Pow(-5), Pow(2), Pow(2)).build(), 1.0, 0.8, 0.0, 1.0, 0.95)
                                  .setOp(1, AmpBuilder(SineW()).ADSR(1, 8000, 0, false, 100, Pow(-5), Pow(2), Pow(2)).build(), 3.5, 1.2, 0.0, 1.0, 0.0)
                                  .setOp(2, AmpBuilder(SineW()).ADSR(1, 2000, 0, false, 100, Pow(-5), Pow(2), Pow(2)).build(), 1.0, -2.0, 0.0, 1.0, 0.99)
                                  .setOp(3, AmpBuilder(SineW()).ADSR(1, 8000, 0, false, 100, Pow(-5), Pow(2), Pow(2)).build(), 3.5, -0.8, 0.0, 1.0, 0.0)
                                  .setOp(4, AmpBuilder(SineW()).ADSR(1, 100, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build(), 0, 323.594, 0.0, 1.0, 0.99)
                                  .setOp(5, AmpBuilder(SineW()).ADSR(1, 100, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build(), 2.0, -2.8, 0.0, 1.0, 0.0)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 1, 0, 0.78 * 2)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 3, 2, 0.75 * 2)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 5, 4, 0.85 * 2)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 5, 5, 0.01)
                                  .build())
                .mul(0.5)
                .ADSR(1, 9000, 0, false, 300, Pow(-5), Pow(3), Pow(1))
                .build();
        case MIDIFile::Instruments::CHROMATIC_PERCUSSION_DULCIMER:
            return AmpBuilder().ks(0.9).ADSR(10, 5000, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build();

            //=====================================

        case MIDIFile::Instruments::ORGAN_HAMMOND_ORGAN:
            return AmpBuilder()
                .src(mksp<SineWaveTable>(1, Array<SineWTArg>({SineWTArg{1, 0.9f}, SineWTArg{2, 0.9f}, SineWTArg{4, 1.0f}, SineWTArg{8, 0.7f}, SineWTArg{16, 0.6f}})))
                .detune(2, 0.2)
                .biquad(RBJParams{FilterPassType::HIGHSHELF, 2000, sampleRate, 0.5, -12.0})
                .mul(0.4)
                .ADSR(10, 1, 0.7, true, 200, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::ORGAN_PERCUSSIVE_ORGAN:
            return TwoStringResonatorBuilder()
                .exciter(0.833, 1)
                .exciterHiCut(0.829, 4.861)
                .exciterHiCutEnv(0.1, 0.1, 215.356, 0.541667)
                .exciterLowCut(0.314, 1)
                .string1(1, 1, 0.5)
                .string2(2, 1, 0.591)
                .stringMix(0)
                .stringEnv(100, 100, 100, true, 0.541667, 100)
                .stringLevel(0.141)
                .comb(1, 1, 1, 0.155)
                .resonator(0, 648, 0)
                .resonatorLevel(0.397)
                .build();
        case MIDIFile::Instruments::ORGAN_ROCK_ORGAN:
            return TwoStringResonatorBuilder()
                .exciter(0.833, 1)
                .exciterHiCut(0.8, 4.861)
                .exciterHiCutEnv(0.1, 0.1, 215.356, 0.618056)
                .exciterLowCut(0.257, 1)
                .string1(1, 1, 0.5)
                .string2(0.5, -1, 0.805)
                .stringMix(-0.622)
                .stringEnv(100, 100, 100, true, 0.541667, 100)
                .stringLevel(0.141)
                .comb(0.5, 1, 1, 0.073)
                .resonator(0, 648, 0)
                .resonatorLevel(0.397)
                .build();
        case MIDIFile::Instruments::ORGAN_CHURCH_ORGAN:
            return TwoStringResonatorBuilder()
                .exciter(0.052, 1)
                .exciterHiCut(0.919, 2.41)
                .exciterHiCutEnv(0.1, 0.1, 215.356, 0.493056)
                .exciterLowCut(0.262, 0.666)
                .string1(1, 1, 0.933)
                .string2(2, 1, 0.933)
                .stringMix(-0.006)
                .stringEnv(132.031, 27.875, 27.875, true, 0.911111, 100)
                .stringLevel(1)
                .comb(0.25, 1, 1, 0.699)
                .resonator(0, 648, 0)
                .resonator(1, 1446.1, 0)
                .resonatorLevel(0.358)
                .build();
        case MIDIFile::Instruments::ORGAN_REED_ORGAN:
            return TwoStringResonatorBuilder()
                .exciter(0.376, 1)
                .exciterHiCut(0.828, 2.269)
                .exciterHiCutEnv(0.1, 0.1, 27.875, 0)
                .exciterLowCut(0.248, 0.666)
                .string1(1, 1, 1)
                .string2(2, 1, 1)
                .stringMix(-0.5)
                .stringEnv(201.469, 27.875, 27.875, true, 0.611111, 100)
                .stringLevel(0.954)
                .comb(1, 1, 1, 0)
                .resonatorLevel(0.358)
                .build();
        case MIDIFile::Instruments::ORGAN_ACCORDIAN:
            return AmpBuilder()
                .src(mksp<SquareWave>())
                .pm(mksp<SineWave>(), 0.65, 1)
                .iir(ButterworthParams{FilterPassType::BANDPASS, 10.1, 9346.7, sampleRate, 1})
                .mul(0.4)
                .biquadEnvVel(70, 127, 1, LOWPASS)
                .ADSR(37, 2000, 0.71, true, 100, Pow(5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::ORGAN_HARMONICA:
            return TwoStringResonatorBuilder()
                .exciter(0.095, 1)
                .exciterHiCut(0.81, 1.844)
                .exciterHiCutEnv(13.9875, 62.5938, 55.65, 0.270833)
                .exciterLowCut(0.248, 0.666)
                .string1(1, 1, 1)
                .string2(2, 1, 1)
                .stringMix(-0.5)
                .stringEnv(277.85, 27.875, 27.875, true, 0.694444, 100)
                .stringLevel(0.598)
                .comb(0.5, 1, 1, 0.848)
                .resonator(0, 648, 0)
                .resonator(1, 3226.8, 0)
                .resonator(2, 4647.6, 0)
                .resonatorLevel(0.358)
                .build();
        case MIDIFile::Instruments::ORGAN_TANGO_ACCORDIAN:
            return AmpBuilder()
                .src(mksp<SquareWave>())
                .pm(mksp<SineWave>(), 0.65, 1)
                .iir(ButterworthParams{FilterPassType::BANDPASS, 10.1, 9346.7, sampleRate, 1})
                .mul(0.4)
                .biquadEnvVel(70, 127, 1, LOWPASS)
                .ADSR(37, 2000, 0.71, true, 100, Pow(5), Pow(5), Pow(5))
                .build();

            //=====================================

        case MIDIFile::Instruments::GUITAR_ACOUSTIC_GUITAR_NYLON:
            return AmpBuilder()
                .src(mksp<SquareWave>())
                .add(mksp<NoiseSrc>())
                .mul(0.5)
                .ks(0.5)
                .ADSR(10, 5000, 0.1, false, 100, Pow(5), Pow(5), Pow(5))
                .biquad(RBJParams{FilterPassType::HIGHPASS, 10, sampleRate, 0.7, 0})
                .biquadEnvVel(70, 127, 1, LOWPASS)
                .clamp(1.2, 1)
                .build();
        case MIDIFile::Instruments::GUITAR_ACOUSTIC_GUITAR_STEEL:
            return AmpBuilder(KarplusStrongBuilder()
                                  .burst(AmpBuilder(mksp<SquareWave>()).add(mksp<NoiseSrc>()).mul(0.5).build())
                                  .alpha(mksp<GraphInterpolator>(DoubleArray({0, 0.5, 55, 0.5, 61, 0.7, 62, 0.95, 128, 0.95})))
                                  .build())
                .ADSR(10, 5000, 0.1, false, 100, Pow(5), Pow(5), Pow(5))
                .biquad(RBJParams{FilterPassType::HIGHPASS, 10, sampleRate, 0.7, 0})
                .biquadEnvVel(70, 127, 1, LOWPASS)
                .clamp(1.2, 1)
                .build();
        case MIDIFile::Instruments::GUITAR_ELECTRIC_GUITAR_JAZZ:
            return AmpBuilder()
                .src(AmpBuilder().src(mksp<Pulse>(0.1, 0.3, 0.1, 0)).add(mksp<NoiseSrc>()).mul(0.5).build())
                .ks(0.5)
                .ADSR(10, 5000, 0.1, false, 100, Pow(5), Pow(5), Pow(5))
                .biquad(RBJParams{FilterPassType::HIGHPASS, 10, sampleRate, 0.7, 0})
                .biquadEnvVel(70, 127, 1, LOWPASS)
                .clamp(1.2, 1)
                .build();
        case MIDIFile::Instruments::GUITAR_ELECTRIC_GUITAR_CLEAN:
            return AmpBuilder()
                .src(AmpBuilder().src(mksp<SquareWave>()).add(mksp<NoiseSrc>()).mul(0.5).build())
                .ks(0.75)
                .ADSR(10, 5000, 0.1, false, 100, Pow(5), Pow(5), Pow(5))
                .biquad(RBJParams{FilterPassType::HIGHPASS, 10, sampleRate, 0.7, 0})
                .biquadEnvVel(70, 127, 1, LOWPASS)
                .clamp(1.2, 1)
                .build();
        case MIDIFile::Instruments::GUITAR_ELECTRIC_GUITAR_MUTED:
            return AmpBuilder()
                .src(AmpBuilder().src(mksp<SquareWave>()).add(mksp<NoiseSrc>()).mul(0.5).build())
                .ks(0.5)
                .ADSR(10, 400, 0, false, 100, Pow(5), Pow(5), Pow(5))
                .biquad(RBJParams{FilterPassType::HIGHPASS, 10, sampleRate, 0.7, 0})
                .biquadEnvVel(70, 127, 1, LOWPASS)
                .clamp(1.2, 1)
                .build();
        case MIDIFile::Instruments::GUITAR_OVERDRIVEN_GUITAR:
            return AmpBuilder()
                .ks(0.85)
                .arctanDistortion(1, 3, 1)
                .biquad(RBJParams{FilterPassType::BELL, 200, sampleRate, 0.6, 4})
                .biquad(RBJParams{FilterPassType::LOWPASS, 4000, sampleRate, 1, 1})
                .clampV(0.9, 0.9)
                .biquadEnvVel(100, 127, 1, LOWPASS)
                .ADSR(10, 50, 1, true, 100, Pow(5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::GUITAR_DISTORTION_GUITAR:
            return AmpBuilder()
                .ks(0.85)
                .biquad(RBJParams{FilterPassType::BELL, 200, sampleRate, 0.6, 5})
                .clampV(100, 0.9)
                .arctanDistortion(1, 25, 1)
                .clampV(0.8, 0.8)
                .noteDSP(DSPGroupBuilder()
                             .begin(DSPGroupBuilder::TYPE_CHAIN)
                             .biquad(RBJParams{FilterPassType::BELL, 500, sampleRate, 0.6, 4})
                             .biquad(RBJParams{FilterPassType::BELL, 1500, sampleRate, 1.0, 8})
                             .biquad(RBJParams{FilterPassType::LOWPASS, 3000, sampleRate, 0.5, 0})
                             .biquad(RBJParams{FilterPassType::HIGHPASS, 10, sampleRate, 1, 0})
                             .build())
                .mul(0.8)
                .biquadEnvVel(100, 127, 1, LOWPASS)
                .ADSR(10, 50, 1, true, 100, Pow(5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::GUITAR_GUITAR_HARMONICS:
            return TwoStringResonatorBuilder()
                .exciter(0.619, 1)
                .exciterHiCut(1, 1)
                .exciterHiCutEnv(100, 100, 100, 0.784722)
                .exciterLowCut(0.01, 1)
                .string1(1, 1, 1)
                .string2(1, 1, 1)
                .stringMix(0)
                .stringEnv(100, 100, 100, true, 0.5, 100)
                .stringLevel(0.125)
                .comb(1, 1, -1, 1)
                .resonatorLevel(1)
                .build();

            //=====================================

        case MIDIFile::Instruments::BASS_ACOUSTIC_BASS:
            return AmpBuilder().src(mksp<SquareWave>()).ks(0.3).mul(1.2).ADSR(5, 1000, 0.3, true, 100, Pow(-5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::BASS_ELECTRIC_BASS_FINGER:
            return TwoStringResonatorBuilder()
                .exciter(0.105, 1)
                .exciterHiCut(0.866, 1)
                .exciterHiCutEnv(0.1, 0.1, 41.7625, 0.125)
                .exciterLowCut(0.01, 1)
                .string1(1, 1, 0.579)
                .string2(1, 1, 0.576)
                .stringMix(0)
                .stringEnv(41.7625, 0.1, 1000, true, 0.5, 141.662)
                .stringLevel(1.0)
                .comb(0.5, 0.274, 0.262, 0.161)
                .resonator(0, 1889.6, 0)
                .resonatorLevel(0.54)
                .build();
        case MIDIFile::Instruments::BASS_ELECTRIC_BASS_PICK:
            return TwoStringResonatorBuilder()
                .exciter(0.105, 1)
                .exciterHiCut(0.866, 1)
                .exciterHiCutEnv(0.1, 0.1, 41.7625, 0.125)
                .exciterLowCut(0.01, 1)
                .string1(1, 1, 0.305)
                .string2(1, 1, 0.323)
                .stringMix(0)
                .stringEnv(41.7625, 0.1, 1000, true, 0.5, 141.662)
                .stringLevel(0.5)
                .comb(0.5, 0.274, 0.262, 0.161)
                .resonator(0, 1889.6, 0)
                .resonatorLevel(0.54)
                .build();
        case MIDIFile::Instruments::BASS_FRETLESS_BASS:
            return AmpBuilder().src(mksp<Pulse>(0.2, 0.7, 0.1, 0)).ks(0.3).mul(1.2).ADSR(5, 1000, 0.3, true, 100, Pow(-5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::BASS_SLAP_BASS_1:
            return AmpBuilder(Matrix6x6ModulationBuilder()
                                  .setOp(0, SineW(), 1.0, 0.0, 0.0, 1.0, 1.0)
                                  .setOp(1, AmpBuilder(SineW()).velMix(1).build(), 1.0, -1.01, 0.0, 1.0, 0.0)
                                  .setOp(2, SineW(), 2.83, 1194, 0.1, 1.0, 0.0)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 1, 0, 3.45)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 2, 0, 1.5)
                                  .build())
                .addMul(mksp<NoiseSrc>(), 0.3)
                .ks(0.60)
                .biquad(RBJParams{FilterPassType::HIGHPASS, 5, sampleRate, 0.3, 6})
                .biquad(RBJParams{FilterPassType::LOWSHELF, 200, sampleRate, 0.3, 6})
                .biquad(RBJParams{FilterPassType::HIGHSHELF, 200, sampleRate, 0.3, -3})
                .ADSR(10, 2000, 0.8, true, 100, Pow(-5), Pow(3), Pow(5))
                .build();
        case MIDIFile::Instruments::BASS_SLAP_BASS_2:
            return AmpBuilder(Matrix6x6ModulationBuilder()
                                  .setOp(0, SineW(), 1.0, 0.0, 0.0, 1.0, 1.0)
                                  .setOp(1, AmpBuilder(SineW()).velMix(1).build(), 1.0, 1.01, 0.0, 1.0, 0.0)
                                  .setOp(2, SineW(), 3.2, 1057, 0.2, 1.0, 0.0)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 1, 0, 3.55)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 2, 0, 1.25)
                                  .build())
                .addMul(mksp<NoiseSrc>(), 0.3)
                .ks(0.60)
                .biquad(RBJParams{FilterPassType::HIGHPASS, 5, sampleRate, 0.3, 6})
                .biquad(RBJParams{FilterPassType::LOWSHELF, 200, sampleRate, 0.3, 6})
                .biquad(RBJParams{FilterPassType::HIGHSHELF, 200, sampleRate, 0.3, -3})
                .ADSR(10, 2000, 0.8, true, 100, Pow(-5), Pow(3), Pow(5))
                .build();
        case MIDIFile::Instruments::BASS_SYNTH_BASS_1:
            return AmpBuilder().src(mksp<SawWave>()).ks(0.3).mul(1.5).ADSR(5, 1000, 0.3, true, 100, Pow(-5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::BASS_SYNTH_BASS_2:
            return AmpBuilder()
                .src(mksp<SawWave>())
                .iir(ButterworthParams{FilterPassType::BANDPASS, 10.1, 1045.8, sampleRate, 2})
                .mul(1.2)
                .ADSR(5, 1000, 0.3, true, 100, Pow(-5), Pow(5), Pow(5))
                .build();

            //=====================================

        case MIDIFile::Instruments::SOLO_STRING_VIOLIN:
            return AmpBuilder()
                .src(mksp<BowedString>(150, 300, 500))
                //.biquadEnvVel(70, 127, 1, LOWPASS)
                .ADSR(30, 100, 0.9, true, 500, Pow(-5), Pow(5), Pow(5))
                .build();

        case MIDIFile::Instruments::SOLO_STRING_VIOLA:
            return AmpBuilder()
                .src(mksp<BowedString>(130, 250, 400))
                //.biquadEnvVel(70, 127, 1, LOWPASS)
                .ADSR(30, 100, 0.9, true, 500, Pow(-5), Pow(5), Pow(5))
                .build();

        case MIDIFile::Instruments::SOLO_STRING_CELLO:
            return AmpBuilder()
                .src(mksp<BowedString>(100, 200, 300))
                //.biquadEnvVel(70, 127, 1, LOWPASS)
                .ADSR(30, 100, 0.9, true, 500, Pow(-5), Pow(5), Pow(5))
                .build();

        case MIDIFile::Instruments::SOLO_STRING_CONTRABASS:
            return AmpBuilder()
                .src(mksp<BowedString>(70, 150, 200))
                //.biquadEnvVel(70, 127, 1, LOWPASS)
                .ADSR(30, 100, 0.9, true, 500, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::SOLO_STRING_TREMOLO_STRINGS:
            return AmpBuilder()
                .src(mksp<BowedString>(150, 300, 500))
                //.biquadEnvVel(70, 127, 1, LOWPASS)
                .ADSR(30, 100, 0.9, true, 500, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::SOLO_STRING_PIZZICATO_STRINGS:
            return AmpBuilder()
                .src(mksp<BowedString>(70, 150, 200))
                .ADSR(1, 1, 1, false, 1000, Pow(-5), Pow(5), Pow(8))
                .addMul(AmpBuilder().src(mksp<Pulse>(0.4, 0.1, 0.1, 0)).ks(0.3).ADSR(10, 1, 1, false, 1500, Pow(-5), Pow(5), Pow(10)).build(), 0.7)
                .biquad(RBJParams{FilterPassType::LOWPASS, 2000, sampleRate, 0.5, 0})
                .biquadEnvVel(70, 127, 1, LOWPASS)
                .build();
        case MIDIFile::Instruments::SOLO_STRING_ORCHESTRAL_HARP:
            return AmpBuilder()
                .src(mksp<Pulse>(0.4, 0.1, 0.1, 0))
                .addMul(mksp<NoiseSrc>(), 0.2)
                .ks(0.3)
                .mul(0.8)
                .ADSR(5, 5000, 0, false, 300, Pow(-5), Pow(8), Pow(5))
                .biquadEnvVel(70, 127, 1, LOWPASS)
                .biquad(RBJParams{FilterPassType::HIGHPASS, 10, sampleRate, 0.7, 0})
                .build();
        case MIDIFile::Instruments::SOLO_STRING_TIMPANI:
            return AmpBuilder(Matrix6x6ModulationBuilder()
                                  .setOp(0, AmpBuilder(SineW()).ADSR(1, 3112, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build(), 0.58, 0.0, 0.0, 1.0, 1.0)
                                  .setOp(1, AmpBuilder(SineW()).ADSR(1, 100, 0, false, 100, Pow(-5), Pow(50), Pow(5)).build(), 0.86, 0.0, 0.0, 1.0, 0.0)
                                  .setOp(2, AmpBuilder(SineW()).ADSR(1, 3111, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build(), 0.58, 0.0, 0.0, 1.0, 1.0)
                                  .setOp(3, AmpBuilder(SineW()).ADSR(1, 1514, 0.05, false, 100, Pow(-5), Pow(5), Pow(2)).build(), 0.0, 47.86, 0.0, 0.1, 0.0)
                                  .setOp(4, AmpBuilder(SineW()).ADSR(1, 1139, 0.05, true, 100, Pow(-5), Pow(3), Pow(5)).build(), 0.0, 53.70, 0.0, 0.8, 0.0)
                                  .setOp(5, AmpBuilder(SineW()).ADSR(1, 1961, 0.13, true, 100, Pow(-5), Pow(2), Pow(5)).build(), 2.0, 0.0, 0.0, 0.4, 0.0)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 1, 0, 8.8)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 1, 1, 0.084)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 3, 2, 10.88)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 4, 3, 10.56)
                                  .setMatrix(Matrix6x6ModulationBuilder::TYPE_FM, 5, 4, 10.36)
                                  .build())
                .ADSR(1, 5000, 0, false, 100, Pow(-5), Pow(1), Pow(1))
                .build();

            //=====================================

        case MIDIFile::Instruments::ENSEMBLE_STRING_ENSEMBLE_1:
            return TwoStringResonatorBuilder()
                .exciter(0.142, 0.612)
                .exciterHiCut(0.693, 1.322)
                .exciterHiCutEnv(0, 0, 0, 1)
                .exciterLowCut(0.407, 0.756)
                .string1(1, 0.866, 0.694)
                .string2(1, 0.866, 0.716)
                .stringMix(0)
                .stringEnv(201.469, 2.78742, 0.1, true, 1, 534.769)
                .stringLevel(0.336)
                .comb(1, 1, 1, 0)
                .resonatorLevel(1)
                .build();
        case MIDIFile::Instruments::ENSEMBLE_STRING_ENSEMBLE_2:
            return TwoStringResonatorBuilder()
                .exciter(0.142, 0.612)
                .exciterHiCut(0.706, 1.994)
                .exciterHiCutEnv(0, 0, 0, 1)
                .exciterLowCut(0.407, 0.756)
                .string1(1, 0.866, 0.694)
                .string2(1, 0.866, 0.716)
                .stringMix(0)
                .stringEnv(200, 2.78742, 0.1, true, 1, 1000)
                .stringLevel(0.336)
                .comb(1, 1, 1, 0)
                .resonatorLevel(1)
                .build();
        case MIDIFile::Instruments::ENSEMBLE_SYNTH_STRINGS_1:
            return TwoStringResonatorBuilder()
                .exciter(mksp<Pulse>(0.0, 0.714, 0.04, 0))
                .exciterHiCut(0.802, 1.994)
                .exciterHiCutEnv(0, 0, 0, 1)
                .exciterLowCut(0.098, 0.756)
                .string1(1, 0.343, 0.47)
                .string2(1, 0.433, 0.559)
                .stringMix(0)
                .stringEnv(200, 2.78742, 0.1, true, 1, 1000)
                .stringLevel(0.007)
                .comb(1, 1, 1, 0)
                .resonatorLevel(1)
                .build();
        case MIDIFile::Instruments::ENSEMBLE_SYNTH_STRINGS_2:
            return TwoStringResonatorBuilder()
                .exciter(mksp<Pulse>(0.0, 0.714, 0.04, 0))
                .exciterHiCut(1, 1.994)
                .exciterHiCutEnv(0, 0, 0, 1)
                .exciterLowCut(0.098, 0.756)
                .string1(1, 0.343, 0.47)
                .string2(1, -0.537, 0.649)
                .stringMix(0.045)
                .stringEnv(200, 2.78742, 0.1, true, 1, 1000)
                .stringLevel(0.022)
                .comb(1, 1, 1, 0)
                .resonatorLevel(1)
                .build();
        case MIDIFile::Instruments::ENSEMBLE_CHOIR_AAHS:
        case MIDIFile::Instruments::ENSEMBLE_SYNTH_VOICE:
            return AmpBuilder().src(getAHarmonic()).mul(2).autoMod(0.2, 0.3, 5.0, 0.75).ADSR(100, 200, 0.9, true, 200, Pow(-5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::ENSEMBLE_VOICE_OOHS:
            return AmpBuilder()
                .src(mksp<SineWaveTable>(269.53125,
                                         Array<SineWTArg>({SineWTArg{269.53125, 1.0}, SineWTArg{525, 0.05}, SineWTArg{784, 0.1}, SineWTArg{1051, 0.1}, SineWTArg{1308, 0.05}, SineWTArg{3122, 0.1}})))
                .autoMod(0.1, 0.3, 5, 0.8)
                .addMul(AmpBuilder(mksp<NoiseSrc>()).biquad(RBJParams{FilterPassType::BANDPASS, 500, sampleRate, 3, 0}).ADSR(1, 20, 0, false, 20, Line(), Line(), Line()).build(), 0.3)
                .AHDSR(5, 50, 180, 0.8, true, 630, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::ENSEMBLE_ORCHESTRA_HIT:
            return AmpBuilder()
                .src(mksp<TriWave>())
                .detune(3, 0.17, 0.3)
                .multyKey(IntArray({-24, -24 + 4, -24 + 7, -12, -12 + 4, -12 + 7, 0, 4, 7, 12, 12 + 4, 12 + 7, 24, 24 + 4, 24 + 7, 36, 36 + 4, 36 + 7}),
                          DoubleArray({1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0.5, 0.5, 0.5}))
                .mul(0.2)
                .ADSR(1, 500, 0, false, 100, Pow(5), Pow(5), Pow(5))
                .addMul(AmpBuilder()
                            .src(mksp<SimpleDrumAmp>(mksp<SineWave>(), 500, 40, 1.0f, SimpleDrumAmp::MODE_FIXED, Pow(-50)))
                            .AR(10, 1000, 1000, Pow(-5), Pow(10))
                            .arctanDistortion(1.0, 15, 1)
                            .add(AmpBuilder()
                                     .src(mksp<SimpleDrumAmp>(mksp<SineWave>(), 1000, 100, 0.1f, SimpleDrumAmp::MODE_FIXED, Pow(-50)))
                                     .AR(10, 100, 100, Pow(-5), Pow(5))
                                     .arctanDistortion(1, 10, 0.3)
                                     .build())
                            .clampV(1, 1, 1)
                            .build(),
                        0.2)
                .clampV(1, 0.2, 7)
                .build();

            //=====================================

        case MIDIFile::Instruments::BRASS_TRUMPET:
            return AmpBuilder()
                .src(mksp<Pulse>(0.0, 0.04, 0.03, 0.0))
                .autoMod(0.7, 0.3, 5.0, 0.1, AmpBuilder().src(mksp<Pulse>(0.2, 0.3, 0.35, 0)).DAHDSR(100, 300, 10, 1, 1, true, 100, 100, Line(), Line(), Line()).build())
                .biquadEnvGroup(DSPGroupBuilder::TYPE_CHAIN,                          //
                                BiquadEnvFilterGroupArgBuilder()                      //
                                    .add(FilterPassType::BELL, NoteFreqAmp, 0.7, 10)  //
                                    .add(FilterPassType::LOWPASS, NoteFreqAmp * 40, 0.5, 0))
                .biquad(RBJParams{FilterPassType::LOWPASS, 18000, sampleRate, 0.20, 0})
                .biquad(RBJParams{FilterPassType::HIGHPASS, 250, sampleRate, 0.20, 0})
                .mul(1.5)
                .ADSR(30, 108, 0.9, true, 100, Pow(5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::BRASS_MUTED_TRUMPET:
            return AmpBuilder()
                .src(mksp<SawWave>())
                .pm(mksp<SineWave>(), 0.15, 1)
                .autoMod(0.2, 0.3, 5.2, 0.75)
                .iir(ButterworthParams{FilterPassType::BANDPASS, 10.1, 5000, sampleRate, 2})
                .ADSR(50, 108, 0.8, true, 100, Pow(5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::BRASS_TROMBONE:
            return AmpBuilder()
                .src(mksp<Pulse>(0.0, 0.04, 0.1, 0.46))
                .biquad(RBJParams{FilterPassType::BANDPASS, 1500, sampleRate, 0.30, 0})
                .autoMod(0.1, 0.1, 5.3, 0.5)
                .mul(3)
                .ADSR(50, 108, 0.8, true, 100, Pow(5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::BRASS_TUBA:
            return AmpBuilder()
                .src(mksp<Pulse>(0.0, 0.04, 0.1, 0.46))
                .biquad(RBJParams{FilterPassType::BANDPASS, 100, sampleRate, 0.30, 0})
                .autoMod(0.1, 0.1, 5.3, 0.5)
                .mul(8)
                .ADSR(50, 762, 0.6, true, 100, Pow(5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::BRASS_FRENCH_HORN:
            return AmpBuilder()
                .src(SawW())
                .autoMod(0.1, 0.1, 5.3, 0.5)
                .detune(3, 0.05)
                .biquad(RBJParams{FilterPassType::BANDPASS, 500, sampleRate, 0.30, 0})
                .ADSR(50, 762, 0.6, true, 100, Pow(5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::BRASS_BRASS_SECTION:
            return AmpBuilder(mksp<Pulse>(0.0, 0.0, 0.1, 0))
                .detune(3, 0.05)
                .biquad(RBJParams{FilterPassType::HIGHPASS, 500, sampleRate, 1, 0})
                .biquad(RBJParams{FilterPassType::LOWPASS, 10000, sampleRate, 0.5, 0})
                .ADSR(50, 100, 0.8, true, 1000, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::BRASS_SYNTH_BRASS_1:
            return AmpBuilder(SawW())
                .detune(3, 0.07)
                .biquadEnv(AmpBuilder().src(ConstAmp(45)).ADSR(100, 500, 0, true, 100, Pow(5), Pow(3), Pow(5)).add(ConstAmp(75)).build(), ConstAmp(1), LOWPASS)
                .ADSR(50, 100, 0.8, true, 1000, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::BRASS_SYNTH_BRASS_2:
            return AmpBuilder(SawW())
                .detune(3, 0.1)
                .biquadEnv(AmpBuilder().src(ConstAmp(30)).ADSR(100, 1000, 0, true, 100, Pow(5), Pow(3), Pow(5)).add(ConstAmp(90)).build(), ConstAmp(1), LOWPASS)
                .ADSR(50, 100, 0.8, true, 1000, Pow(-5), Pow(5), Pow(5))
                .build();

            //=====================================

        case MIDIFile::Instruments::REED_SOPRANO_SAX:
            // 萨克斯四兄弟都是"单簧片 + 圆锥管"，音源是锯齿波一族，越大的管子：
            //   1) 音源越接近"纯锯齿波"（起音边沿越直）=> 谐波越多越丰富
            //   2) 管体低通基数开得越大 => 低音萨克斯留在带内的谐波最多，听起来最"刺"
            //   反过来说高音萨克斯应该是最收敛的（边沿圆滑、谐波少）
            // 共振峰一律用"串联的宽峰 BELL"（Q 1.4~1.5）：只染味道，
            // 不会像窄带通那样在某个谐波上嗡嗡共振（那才是之前那种假"刺"）
            return AmpBuilder()
                .src(mksp<Pulse>(0.0, 0.6, 0.25, 0))
                .pm(mksp<SineWave>(), 0.15, 3)
                .biquadEnvGroup(DSPGroupBuilder::TYPE_CHAIN, BiquadEnvFilterGroupArgBuilder()
                                                                 .add(FilterPassType::BELL, 1200, 1.4, 4)
                                                                 .add(FilterPassType::BELL, 2600, 1.5, 3)
                                                                 .add(FilterPassType::LOWPASS, NoteFreqAmp * 4 + ConstAmp(2400), 0.7, 0))
                .addMul(getWindChiff(sampleRate, 2600, 1.2, 0.08), 1.0)
                .addMul(getWindAir(sampleRate, 1800, 1.4, 0.05, 25), 1.0)
                .autoMod(0.09, 0.09, 5.3, 0.8)
                .mul(0.5)
                .ADSR(28, 120, 0.9, true, 90, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::REED_ALTO_SAX:
            return AmpBuilder()
                .src(mksp<Pulse>(0.0, 0.7, 0.18, 0))
                .pm(mksp<SineWave>(), 0.20, 3)
                .biquadEnvGroup(DSPGroupBuilder::TYPE_CHAIN, BiquadEnvFilterGroupArgBuilder()
                                                                 .add(FilterPassType::BELL, 900, 1.4, 4)
                                                                 .add(FilterPassType::BELL, 1900, 1.5, 3)
                                                                 .add(FilterPassType::LOWPASS, NoteFreqAmp * 4 + ConstAmp(2600), 0.7, 0))
                .addMul(getWindChiff(sampleRate, 1900, 1.2, 0.10), 1.0)
                .addMul(getWindAir(sampleRate, 1400, 1.4, 0.06, 30), 1.0)
                .autoMod(0.10, 0.10, 5.2, 0.8)
                .mul(0.5)
                .ADSR(32, 120, 0.9, true, 90, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::REED_TENOR_SAX:
            return AmpBuilder()
                .src(mksp<Pulse>(0.0, 0.85, 0.1, 0))
                .pm(mksp<SineWave>(), 0.25, 3)
                .biquadEnvGroup(DSPGroupBuilder::TYPE_CHAIN, BiquadEnvFilterGroupArgBuilder()
                                                                 .add(FilterPassType::BELL, 700, 1.4, 4)
                                                                 .add(FilterPassType::BELL, 1500, 1.5, 3)
                                                                 .add(FilterPassType::LOWPASS, NoteFreqAmp * 4 + ConstAmp(2800), 0.7, 0))
                .addMul(getWindChiff(sampleRate, 1600, 1.2, 0.11), 1.0)
                .addMul(getWindAir(sampleRate, 1200, 1.4, 0.07, 34), 1.0)
                .autoMod(0.10, 0.10, 5.1, 0.8)
                .mul(0.55)
                .ADSR(36, 120, 0.9, true, 95, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::REED_BARITONE_SAX:
            // 低音萨克斯：音源就是纯锯齿波，管体低通基数也最大
            // => 带内谐波最多、最丰富、最"刺"，这是它该有的样子
            return AmpBuilder()
                .src(mksp<Pulse>(0.0, 0.91, 0.06, 0))
                .pm(mksp<SineWave>(), 0.30, 3)
                .biquadEnvGroup(DSPGroupBuilder::TYPE_CHAIN, BiquadEnvFilterGroupArgBuilder()
                                                                 .add(FilterPassType::BELL, 500, 1.4, 4)
                                                                 .add(FilterPassType::BELL, 1100, 1.5, 3)
                                                                 .add(FilterPassType::LOWPASS, NoteFreqAmp * 4 + ConstAmp(3200), 0.7, 0))
                .addMul(getWindChiff(sampleRate, 1250, 1.2, 0.12), 1.0)
                .addMul(getWindAir(sampleRate, 950, 1.4, 0.09, 42), 1.0)
                .autoMod(0.10, 0.10, 5.0, 0.9)
                .mul(0.6)
                .ADSR(42, 130, 0.9, true, 100, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::REED_OBOE:
            // 双簧管要的是"温暖"，不是扎耳：
            //   1) 音源用宽一点、边沿更圆滑的脉冲（高次谐波少），PM 也轻
            //   2) 提升低频胸腔区(600)，中高只留一个很宽的存在感(1800)，3k 以上压一点
            //   3) 全是宽峰(Q 1.0~1.2)：既不会有人声那种峰，也不会某个按键突然变尖
            //   4) 管体低通跟着音高走，各个音区音色统一
            return AmpBuilder()
                .src(mksp<Pulse>(0.3, 0.14, 0.14, 0))
                .pm(mksp<SineWave>(), 0.15, 3)
                .biquadEnvGroup(DSPGroupBuilder::TYPE_CHAIN, BiquadEnvFilterGroupArgBuilder()
                                                                 .add(FilterPassType::BELL, 600, 1.0, 4)
                                                                 .add(FilterPassType::BELL, 1800, 1.2, 3)
                                                                 .add(FilterPassType::BELL, 3200, 1.0, -4)
                                                                 .add(FilterPassType::LOWPASS, NoteFreqAmp * 6 + ConstAmp(2200), 0.7, 0))
                .addMul(getWindChiff(sampleRate, 2200, 1.0, 0.05), 1.0)
                .addMul(getWindAir(sampleRate, 1800, 1.2, 0.04, 25), 1.0)
                .autoMod(0.09, 0.06, 5.2, 0.8)
                .mul(0.5)
                .ADSR(30, 120, 0.9, true, 90, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::REED_ENGLISH_HORN:
            // 英国管：同样温暖，整体再低一点、更圆更暗
            return AmpBuilder()
                .src(mksp<Pulse>(0.35, 0.16, 0.16, 0))
                .pm(mksp<SineWave>(), 0.14, 3)
                .biquadEnvGroup(DSPGroupBuilder::TYPE_CHAIN, BiquadEnvFilterGroupArgBuilder()
                                                                 .add(FilterPassType::BELL, 450, 1.0, 4)
                                                                 .add(FilterPassType::BELL, 1400, 1.2, 3)
                                                                 .add(FilterPassType::BELL, 2800, 1.0, -4)
                                                                 .add(FilterPassType::LOWPASS, NoteFreqAmp * 5 + ConstAmp(1800), 0.7, 0))
                .addMul(getWindChiff(sampleRate, 2000, 1.0, 0.06), 1.0)
                .addMul(getWindAir(sampleRate, 1600, 1.2, 0.05, 28), 1.0)
                .autoMod(0.09, 0.07, 5.1, 0.8)
                .mul(0.5)
                .ADSR(34, 130, 0.9, true, 100, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::REED_BASSOON:
            // 巴松：簧片大而软、管长 => 暗、厚、气声最多
            return AmpBuilder()
                .src(mksp<Pulse>(0.4, 0.08, 0.08, 0))
                .pm(mksp<SineWave>(), 0.25, 3)
                .biquadEnvGroup(DSPGroupBuilder::TYPE_CHAIN, BiquadEnvFilterGroupArgBuilder()
                                                                 .add(FilterPassType::BELL, 440, 1.5, 4)
                                                                 .add(FilterPassType::BELL, 1200, 1.5, 3)
                                                                 .add(FilterPassType::LOWPASS, NoteFreqAmp * 4 + ConstAmp(900), 0.7, 0))
                .addMul(getWindChiff(sampleRate, 1200, 1.2, 0.10), 1.0)
                .addMul(getWindAir(sampleRate, 800, 1.4, 0.10, 40), 1.0)
                .autoMod(0.08, 0.08, 4.9, 0.9)
                .mul(0.55)
                .ADSR(40, 130, 0.9, true, 100, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::REED_CLARINET:
            // 单簧管：圆柱管只保留奇次谐波 => 音源要用真正的方波（不是正弦！），
            // 这就是单簧管"空、木"的音色来源；再加一点气声和很淡的颤音
            return AmpBuilder()
                .src(mksp<Pulse>(0.5, 0, 0, 0))
                .pm(mksp<SineWave>(), 0.10, 3)
                .biquadEnvGroup(DSPGroupBuilder::TYPE_CHAIN, BiquadEnvFilterGroupArgBuilder()
                                                                 .add(FilterPassType::BELL, 1500, 1.6, 5)
                                                                 .add(FilterPassType::BELL, 3200, 1.8, 4)
                                                                 .add(FilterPassType::LOWPASS, NoteFreqAmp * 6 + ConstAmp(1600), 0.7, 0))
                .addMul(getWindChiff(sampleRate, 3200, 1.3, 0.06), 1.0)
                .addMul(getWindAir(sampleRate, 1600, 1.5, 0.05, 28), 1.0)
                .autoMod(0.05, 0.05, 5.0, 1.0)
                .mul(0.45)
                .ADSR(30, 110, 0.9, true, 85, Pow(-5), Pow(5), Pow(5))
                .build();

            //=====================================

        case MIDIFile::Instruments::PIPE_PICCOLO:
            // 短笛：小管 + 高音 => 很亮、气声明显，起音先有一口气
            // 音源几乎是正弦，只让 pm 比例 2 加一点点二次谐波（边棱音的特征）
            return AmpBuilder()
                .src(mksp<SineWave>())
                .pm(mksp<SineWave>(), 0.10, 2)
                .biquadEnvGroup(DSPGroupBuilder::TYPE_PARALLEL,
                                BiquadEnvFilterGroupArgBuilder().add(FilterPassType::LOWPASS, NoteFreqAmp * 5 + ConstAmp(3200), 0.7, 0).add(FilterPassType::BANDPASS, 3400, 2.5, 0))
                .addMul(getWindChiff(sampleRate, 4200, 1.0, 0.16), 1.0)
                .addMul(getWindAir(sampleRate, 3200, 1.0, 0.11, 20), 1.0)
                .autoMod(0.10, 0.07, 5.6, 0.7)
                .mul(0.5)
                .ADSR(22, 90, 0.9, true, 70, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::PIPE_FLUTE:
            // 长笛：气声就是它的灵魂（这一层比音源本身还重要），
            // 颤音是音高的、而且要等音稳了才出来（autoMod 的延迟 0.9s）
            return AmpBuilder()
                .src(mksp<SineWave>())
                .pm(mksp<SineWave>(), 0.13, 2)
                .biquadEnvGroup(DSPGroupBuilder::TYPE_PARALLEL,
                                BiquadEnvFilterGroupArgBuilder().add(FilterPassType::LOWPASS, NoteFreqAmp * 5 + ConstAmp(2400), 0.7, 0).add(FilterPassType::BANDPASS, 2400, 2.2, 0))
                .addMul(getWindChiff(sampleRate, 3200, 1.0, 0.15), 1.0)
                .addMul(getWindAir(sampleRate, 2600, 1.0, 0.18, 35), 1.0)
                .autoMod(0.13, 0.09, 5.2, 0.9)
                .mul(0.5)
                .ADSR(35, 120, 0.92, true, 110, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::PIPE_RECORDER:
            // 竖笛：比长笛多一点木质和高次谐波（三角波 + 很浅的 pm），边棱的"咝"更靠前
            return AmpBuilder()
                .src(mksp<TriWave>())
                .pm(mksp<SineWave>(), 0.06, 2)
                .biquadEnvGroup(DSPGroupBuilder::TYPE_PARALLEL,
                                BiquadEnvFilterGroupArgBuilder().add(FilterPassType::LOWPASS, NoteFreqAmp * 5 + ConstAmp(2800), 0.7, 0).add(FilterPassType::BANDPASS, 2800, 3, 0))
                .addMul(getWindChiff(sampleRate, 3400, 1.1, 0.13), 1.0)
                .addMul(getWindAir(sampleRate, 2800, 1.1, 0.12, 28), 1.0)
                .autoMod(0.08, 0.07, 5.4, 0.8)
                .mul(0.5)
                .ADSR(26, 100, 0.92, true, 85, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::PIPE_PAN_FLUTE:
            // 排箫：共鸣体还是用原来的双弦物理模型，只把"吹"的那口气补上
            return AmpBuilder()
                .src(TwoStringResonatorBuilder()
                         .exciter(AmpBuilder().src(mksp<Pulse>(0.3, 0.2, 0.2, 0)).add(mksp<NoiseSrc>()).build())
                         .exciterHiCut(0.93, 1)
                         .exciterHiCutEnv(97.2222, 0, 0, 0.791667)
                         .exciterLowCut(0.11, 1)
                         .string1(1, 0.015, 0.466)
                         .string2(2, -0.015, 0.477)
                         .stringMix(0.015)
                         .stringEnv(0, 0, 62.5, true, 0.875, 100)
                         .stringLevel(0.022)
                         .comb(1, 1, -1, 0)
                         .resonatorLevel(1)
                         .build())
                .addMul(getWindChiff(sampleRate, 3000, 1.1, 0.15), 1.0)
                .addMul(getWindAir(sampleRate, 2200, 1.1, 0.17, 24), 1.0)
                .mul(0.9)
                .ADSR(26, 140, 0.9, true, 120, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::PIPE_BOTTLE_BLOW:
            // 吹瓶子：空气在瓶腔里打转 => 气声更低更闷，起音更"呼"
            return AmpBuilder()
                .src(TwoStringResonatorBuilder()
                         .exciter(AmpBuilder().src(mksp<Pulse>(0.3, 0.2, 0.2, 0)).add(mksp<NoiseSrc>()).build())
                         .exciterHiCut(0.76, 1)
                         .exciterHiCutEnv(97.2222, 0, 0, 0.791667)
                         .exciterLowCut(0.11, 1)
                         .string1(1, 0.015, 0.789)
                         .string2(2, -0.09, 0.808)
                         .stringMix(0.015)
                         .stringEnv(0, 0, 62.5, true, 0.875, 100)
                         .stringLevel(0.022)
                         .comb(1, 1, -1, 0)
                         .resonatorLevel(1)
                         .build())
                .addMul(getWindChiff(sampleRate, 1600, 0.9, 0.16), 1.0)
                .addMul(getWindAir(sampleRate, 1100, 0.9, 0.20, 30), 1.0)
                .mul(0.9)
                .ADSR(30, 150, 0.9, true, 130, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::PIPE_SHAKUHACHI:
            // 尺八：要"瞬间就来"的声音，不是长长地渐强进来
            //   => 8ms 起音（一下就到位），只在最开头带一口短气（2ms 起、45ms 就过去）
            //   持续气声压低（原来 0.22 太大，听着只剩噪声）
            return AmpBuilder()
                .src(TwoStringResonatorBuilder()
                         .exciter(AmpBuilder().src(mksp<Pulse>(0.3, 0.2, 0.2, 0)).add(mksp<NoiseSrc>()).build())
                         .exciterHiCut(0.91, 1)
                         .exciterHiCutEnv(256.944, 0, 0, 0.909722)
                         .exciterLowCut(0.04, 1)
                         .string1(1, 0.015, 0.789)
                         .string2(2, -0.09, 0.808)
                         .stringMix(0.015)
                         .stringEnv(0, 0, 62.5, true, 0.875, 100)
                         .stringLevel(0.015)
                         .comb(0.508, 1, -1, 0)
                         .resonatorLevel(1)
                         .build())
                .addMul(getWindChiff(sampleRate, 2000, 1.0, 0.07, 2, 45), 1.0)
                .addMul(getWindAir(sampleRate, 1800, 1.0, 0.06, 10), 1.0)
                .mul(0.95)
                .ADSR(8, 130, 0.92, true, 140, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::PIPE_WHISTLE:
            // 口哨：音源是纯正弦，颤音是音高的、很宽而且带延迟
            // （原来那 30% 音量的 5Hz 颤音听起来像发抖，不像口哨）
            return AmpBuilder()
                .src(mksp<SineWave>())
                .biquadEnvGroup(DSPGroupBuilder::TYPE_PARALLEL,
                                BiquadEnvFilterGroupArgBuilder().add(FilterPassType::LOWPASS, NoteFreqAmp * 6 + ConstAmp(4000), 0.7, 0).add(FilterPassType::BANDPASS, 3600, 2, 0))
                .addMul(getWindChiff(sampleRate, 4200, 1.0, 0.02), 1.0)
                .addMul(getWindAir(sampleRate, 3600, 1.0, 0.015, 30), 1.0)
                .autoMod(0.18, 0.10, 5.4, 1.1)
                .mul(0.5)
                .ADSR(28, 100, 0.95, true, 90, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::PIPE_OCARINA:
            // 陶笛：小腔体，圆润偏"空"，气声适中、颤音很轻
            return AmpBuilder()
                .src(mksp<SineWave>())
                .pm(mksp<SineWave>(), 0.08, 2)
                .biquadEnvGroup(DSPGroupBuilder::TYPE_PARALLEL,
                                BiquadEnvFilterGroupArgBuilder().add(FilterPassType::LOWPASS, NoteFreqAmp * 4 + ConstAmp(2000), 0.7, 0).add(FilterPassType::BANDPASS, 1800, 2.5, 0))
                .addMul(getWindChiff(sampleRate, 2200, 1.1, 0.09), 1.0)
                .addMul(getWindAir(sampleRate, 1600, 1.2, 0.12, 30), 1.0)
                .autoMod(0.06, 0.06, 5.0, 0.9)
                .mul(0.5)
                .ADSR(30, 110, 0.92, true, 95, Pow(-5), Pow(5), Pow(5))
                .build();

            //=====================================

        case MIDIFile::Instruments::LEAD_SQUARE:
            return AmpBuilder()
                .src(NearestAmpSetBuilder().add(24, mksp<Pulse>(0.125, 0, 0, 0)).add(60, mksp<Pulse>(0.25, 0, 0, 0)).add(72, mksp<Pulse>(0.5, 0, 0, 0)).build())
                //.autoMod(0.2, 0.2, 7, 0.75)
                .detune(3, 0.15)
                .mul(0.707)
                .biquad(RBJParams{FilterPassType::HIGHPASS, 10, sampleRate, 0.7, 0})
                .biquadEnvVel(90, 127, 1, LOWPASS)
                .AHDSR(5, 30, 300, 0.75, true, 300, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::LEAD_SAWTOOTH:
            return AmpBuilder()
                .src(mksp<SawWave>())
                //.autoMod(0.2, 0.2, 7.5, 0.75)
                .detune(3, 0.15)
                .biquadEnvVel(90, 127, 1, LOWPASS)
                .AHDSR(5, 30, 300, 0.75, true, 300, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::LEAD_CALIOPE_LEAD:
            return TwoStringResonatorBuilder()
                .exciter(mksp<SawWave>())
                .exciterHiCut(0.82, 1.01)
                .exciterHiCutEnv(0, 0, 145.833, 0.638889)
                .exciterLowCut(0.35, 0.93)
                .string1(1, 0.181, 0.502)
                .string2(1, 0.536, 0.495)
                .stringMix(0.024)
                .stringEnv(100, 0, 100, true, 0.6875, 100)
                .stringLevel(0.03)
                .comb(1, 1, -1, 0)
                .resonatorLevel(1)
                .build();
        case MIDIFile::Instruments::LEAD_CHIFF_LEAD:
            return AmpBuilder()
                .src(mksp<SawWave>())
                .biquadEnv(NoteIDAmp + ConstAmp(10) + (AmpBuilder(ConstAmp(30)).ADSR(5, 1000, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build()), ConstAmp(1), LOWPASS)
                .ADSR(100, 200, 0.9, true, 200, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::LEAD_CHARANG:
            return AmpBuilder()
                .src(mksp<SawWave>())
                .biquadEnv(NoteIDAmp + ConstAmp(30) + (AmpBuilder(ConstAmp(10)).ADSR(5, 1000, 0, false, 100, Pow(5), Pow(5), Pow(5)).build()), ConstAmp(1), LOWPASS)
                .biquad(RBJParams{FilterPassType::LOWPASS, 6000, sampleRate, 1, 0})
                .ADSR(100, 200, 0.9, true, 200, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::LEAD_VOICE:
            return AmpBuilder().src(getAHarmonic()).detune(3, 0.2).autoMod(0.2, 0.3, 5.5, 0.75).ADSR(100, 200, 0.9, true, 200, Pow(-5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::LEAD_FIFTHS:
            return AmpBuilder()
                .src(mksp<SawWave>())
                .add(ConstFreq(mksp<SawWave>(), NotePhase * (3.0 / 2.0)))
                .autoMod(0.3, 0.3, 5.4, 0.75)
                .mul(0.5)
                .detune(3, 0.15)
                .biquadEnvVel(90, 127, 1, LOWPASS)
                .AHDSR(5, 30, 300, 0.75, true, 300, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::LEAD_BASS_LEAD:
            return AmpBuilder()
                .src(mksp<SawWave>())
                .biquadEnv(NoteIDAmp + ConstAmp(30) + (AmpBuilder(ConstAmp(30)).ADSR(5, 1000, 0, false, 100, Pow(-5), Pow(5), Pow(5)).build()), ConstAmp(1), LOWPASS)
                .biquad(RBJParams{FilterPassType::LOWPASS, 6000, sampleRate, 1, 0})
                .ADSR(50, 200, 0.9, true, 200, Pow(-5), Pow(5), Pow(5))
                .build();

            //=====================================

        case MIDIFile::Instruments::PAD_NEW_AGE:
            return AmpBuilder()
                .src(TwoStringResonatorBuilder()
                         .exciter(0, 1)
                         .exciterHiCut(0.677, 0.76)
                         .exciterHiCutEnv(0, 0, 48.7062, 1)
                         .exciterLowCut(0.248, 0.666)
                         .string1(1, -0.512, 0.716)
                         .string2(1, 1, 0.774)
                         .stringMix(0.018)
                         .stringEnv(0.1, 27.875, 27.875, true, 1, 2000)
                         .stringLevel(1)
                         .comb(0.251, 1, -0.36, 0.387)
                         .resonatorLevel(0.358)
                         .build())
                .mul(2)
                .build();
        case MIDIFile::Instruments::PAD_WARM:
            return TwoStringResonatorBuilder()
                .exciter(0.09, 1)
                .exciterHiCut(0.547, 2.41)
                .exciterHiCutEnv(0.1, 48.7062, 659.756, 0.0972218)
                .exciterLowCut(0.248, 0.666)
                .string1(1, 1, 0.555)
                .string2(1, 1, 0.558)
                .stringMix(-0.006)
                .stringEnv(2000, 27.875, 27.875, true, 1, 2000)
                .stringLevel(1)
                .comb(1, 1, 1, 0)
                .resonator(0, 648, 0)
                .resonator(1, 1446.1, 0)
                .resonatorLevel(0.358)
                .build();
        case MIDIFile::Instruments::PAD_POLYSYNTH:
            return TwoStringResonatorBuilder()
                .exciter(0.09, 1)
                .exciterHiCut(0.843, 0.76)
                .exciterHiCutEnv(0.1, 69.5375, 319.512, 0.631944)
                .exciterLowCut(0.248, 0.666)
                .string1(1, 1, 0.732)
                .string2(1, 1, 0.738)
                .stringMix(-0.006)
                .stringEnv(0.1, 27.875, 27.875, true, 1, 1000)
                .stringLevel(0.872)
                .comb(1, -0.463, -0.47, 0.314)
                .resonatorLevel(0.358)
                .build();
        case MIDIFile::Instruments::PAD_CHOIR:
            return AmpBuilder().src(getAHarmonic()).autoMod(0.2, 0.3, 5.0, 0.75).ADSR(100, 200, 0.9, true, 200, Pow(-5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::PAD_BOWED:
            return AmpBuilder()
                .src(TwoStringResonatorBuilder()
                         .exciter(0.148, 1)
                         .exciterHiCut(0.648, 1.279)
                         .exciterHiCutEnv(48.7062, 0.1, 0.1, 0.611111)
                         .exciterLowCut(0.048, 0.666)
                         .string1(2, 1, 0.512)
                         .string2(1, 1, 0.497)
                         .stringMix(0.018)
                         .stringEnv(1000, 27.875, 27.875, true, 1, 2000)
                         .stringLevel(0.96)
                         .comb(0.251, 1, -0.36, 0.256)
                         .resonatorLevel(0.082)
                         .build())
                .mul(2)
                .build();
        case MIDIFile::Instruments::PAD_METALLIC:
            return AmpBuilder()
                .src(TwoStringResonatorBuilder()
                         .exciter(0.09, 1)
                         .exciterHiCut(0.843, 0.76)
                         .exciterHiCutEnv(0.1, 69.5375, 319.512, 0.618055)
                         .exciterLowCut(0.248, 0.666)
                         .string1(1, 1, 0.497)
                         .string2(1, 1, 0.491)
                         .stringMix(-0.006)
                         .stringEnv(3000, 27.875, 27.875, true, 1, 2000)
                         .stringLevel(0.369)
                         .comb(0.509, -0.226, -0.207, 0.25)
                         .resonatorLevel(0.358)
                         .build())
                .mul(8)
                .build();
        case MIDIFile::Instruments::PAD_HALO:
            return AmpBuilder()
                .src(TwoStringResonatorBuilder()
                         .exciter(0.09, 1)
                         .exciterHiCut(0.738, 0.76)
                         .exciterHiCutEnv(0.1, 0.1, 319.512, 0.520833)
                         .exciterLowCut(0.248, 0.666)
                         .string1(2, 1, 0.497)
                         .string2(1, 1, 0.491)
                         .stringMix(-0.006)
                         .stringEnv(1000, 27.875, 27.875, true, 1, 2000)
                         .stringLevel(1)
                         .comb(0.25, -0.518, -0.39, 0.799)
                         .resonatorLevel(0.358)
                         .build())
                .mul(2)
                .build();
        case MIDIFile::Instruments::PAD_SWEEP:
            return AmpBuilder()
                .src(TwoStringResonatorBuilder()
                         .exciter(0, 1)
                         .exciterHiCut(0.724, 0.76)
                         .exciterHiCutEnv(0.1, 0.1, 48.7058, 1)
                         .exciterLowCut(0.248, 0.666)
                         .string1(1, -0.512, 1)
                         .string2(1, 1, 1)
                         .stringMix(-0.006)
                         .stringEnv(1000, 27.875, 27.875, true, 1, 2000)
                         .stringLevel(1)
                         .comb(0.25, 1, -0.39, 0.799)
                         .resonatorLevel(0.358)
                         .build())
                .mul(2)
                .build();

            //=====================================

        case MIDIFile::Instruments::FX_RAIN:
            // 雨声 = 低频"雨幕轰鸣"（雨声的厚度都在这里）+ 中频沙沙 + 离散雨滴，
            // 只做高频噪声会变成"嘶嘶"的电视雪花声
            return AmpBuilder()
                // 1. 雨幕轰鸣：低频噪声 + 低频架提升
                .src(mksp<NoiseSrc>())
                .iir(ButterworthParams{FilterPassType::LOWPASS, 0, 900.0, sampleRate, 2})
                .biquad(RBJParams{FilterPassType::LOWSHELF, 180, sampleRate, 0.7, 7})
                .biquad(RBJParams{FilterPassType::BELL, 400, sampleRate, 0.8, 5})
                .mul(1.6)
                // 2. 中频沙沙：带通 + 高频架衰减
                .addMul(AmpBuilder()
                            .src(mksp<NoiseSrc>())
                            .iir(ButterworthParams{FilterPassType::BANDPASS, 400, 3500.0, sampleRate, 2})
                            .biquad(RBJParams{FilterPassType::HIGHSHELF, 4000, sampleRate, 0.7, -12})
                            .build(),
                        1.0)
                // 3. 雨滴：短促的高频点击，由琶音器不规则地"落"下来（每滴的中心频率都不同）
                .addMul(mksp<ArpeggiatorTrigger>(getRainDrop(sampleRate), IntArray{0, 5, 12, 3, 19, 8, 24, 1, 15, 7}, 12.0), 0.8)
                // 4. 慢速雨势起伏 + 外面的淡入淡出（最外层决定音符生命周期）
                .mul(mksp<MultiStageEnvelope>(getRainPattern()))
                .mul(0.25)
                .ADSR(800, 0, 1, true, 1500, Pow(3), Pow(2), Pow(3))
                .build();
        case MIDIFile::Instruments::FX_SOUNDTRACK:
            return AmpBuilder().src(mksp<TriWave>()).pm(mksp<TriWave>(), 0.61, 1).ADSR(90, 1628, 0.49, true, 991, Pow(5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::FX_CRYSTAL:
            return AmpBuilder().src(mksp<SineWave>()).pm(mksp<SineWave>(), 0.09, 6).am(mksp<SineWave>(), 0.35, 6.3).ADSR(10, 0, 1, false, 1500, Pow(5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::FX_ATMOSPHERE:
            return AmpBuilder().src(mksp<SineWave>()).pm(mksp<SineWave>(), 0.2, 1).ADSR(10, 1025, 0.26, true, 100, Pow(5), Pow(5), Pow(5)).clamp(0.87, 0.29).build();
        case MIDIFile::Instruments::FX_BRIGHTNESS:
            return AmpBuilder()
                .src(mksp<SineWave>())
                .pm(mksp<SineWave>(), 0.19, 1)
                .ADSR(33, 694, 0.68, true, 171, Pow(5), Pow(5), Pow(5))
                .iir(ButterworthParams{FilterPassType::BANDPASS, 10.1, 552.1, sampleRate, 1})
                .build();
        case MIDIFile::Instruments::FX_GOBLINS:
            return AmpBuilder().src(mksp<SineWave>()).pm(mksp<SineWave>(), 0.04, 0.09090909090909091).am(mksp<SineWave>(), 0.51, 6).ADSR(200, 2455, 0.44, true, 1500, Pow(5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::FX_ECHOES:
            return AmpBuilder().src(getAHarmonic()).autoMod(0.2, 0.3, 5.5, 0.75).detune(3, 0.2).ADSR(100, 200, 0.9, true, 200, Pow(-5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::FX_SCI_FI:
            return AmpBuilder().src(mksp<SawWave>()).biquadEnv(NoteIDAmp + ConstAmp(25), ConstAmp(1), LOWPASS).ADSR(100, 200, 0.9, true, 200, Pow(-5), Pow(5), Pow(5)).build();

            //=====================================

        case MIDIFile::Instruments::ETHNIC_SITAR:
            return AmpBuilder().src(mksp<Sitar>()).ADSR(50, 5000, 0, false, 100, Pow(5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::ETHNIC_BANJO:
            return AmpBuilder().ks(0.22).iir(ButterworthParams{FilterPassType::BANDPASS, 100, 6000.0, sampleRate, 2}).ADSR(10, 1500, 0, false, 100, Pow(-20), Pow(8), Pow(5)).build();
        case MIDIFile::Instruments::ETHNIC_SHAMISEN:
            return AmpBuilder().ks(0.2).ADSR(10, 1500, 0, false, 100, Pow(-20), Pow(8), Pow(5)).build();
        case MIDIFile::Instruments::ETHNIC_KOTO:
            return AmpBuilder().ks(0.85).ADSR(10, 3000, 0, false, 100, Pow(-20), Pow(8), Pow(5)).build();
        case MIDIFile::Instruments::ETHNIC_KALIMBA:
            return AmpBuilder()
                .src(mksp<SineWave>())
                .pm(mksp<SineWave>(), 0.09, 1)
                .addMul(AmpBuilder().src(mksp<SineWave>()).pm(mksp<SineWave>(), 0.7, 1).noteShift(32).ADSR(4, 1, 1, false, 300, Pow(5), Pow(5), Pow(5)).build(), 0.05)
                .ADSR(4, 359, 0.4, false, 937, Pow(5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::ETHNIC_BAGPIPE:
            return AmpBuilder()
                .src(mksp<Pulse>(0.136, 0.015, 0.0087, 0))
                .add(ConstFreq(mksp<Pulse>(0.136, 0.015, 0.0087, 0), NotePhase * 1.5))
                .add(ConstFreq(mksp<Pulse>(0.136, 0.015, 0.0087, 0), NotePhase * 2))
                .add(ConstFreq(mksp<Pulse>(0.136, 0.015, 0.0087, 0), NotePhase * 4))
                .biquadEnvGroup(DSPGroupBuilder::TYPE_CHAIN, BiquadEnvFilterGroupArgBuilder()
                                                                 .add(FilterPassType::LOWSHELF, NoteFreqAmp * 4, 1, -15)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * 8, 10, 5)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * 11, 1, -12)
                                                                 .add(FilterPassType::NOTCH, 13000, 3, 0)
                                                                 .add(FilterPassType::NOTCH, NoteFreqAmp * 1.5, 10, 0)
                                                                 .add(FilterPassType::NOTCH, NoteFreqAmp * 4.5, 10, 0)
                                                                 .add(FilterPassType::NOTCH, NoteFreqAmp * 7.5, 10, 0)
                                                                 .add(FilterPassType::HIGHPASS, 10, 1, 0)
                                                                 .add(FilterPassType::HIGHSHELF, 5000, 0.3, -9)
                                                                 .add(FilterPassType::LOWPASS, 15000, 0.3, 0))
                .ADSR(50, 359, 0.9, true, 300, Pow(5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::ETHNIC_FIDDLE:
            return AmpBuilder().src(mksp<BowedString>(150, 300, 500)).ADSR(100, 100, 0.9, true, 500, Pow(-5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::ETHNIC_SHANAI:
            return AmpBuilder()
                .src(mksp<Pulse>(0.08, 0.02, 0.037, 0))
                .biquadEnvGroup(DSPGroupBuilder::TYPE_CHAIN, BiquadEnvFilterGroupArgBuilder()
                                                                 .add(FilterPassType::BANDPASS, 1431, 1.7, 0)
                                                                 .add(FilterPassType::NOTCH, NoteFreqAmp * 8, 5, 0)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp, 10, -5)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * 2, 10, -5)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * 6, 10, -27)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * 9, 10, 12)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * 16, 2, 7))
                .ADSR(50, 359, 0.9, true, 300, Pow(5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::PERCUSSIVE_TINKLE_BELL:
            return AmpBuilder(mksp<SineWave>())
                .pm(AmpBuilder(mksp<SineWave>()).freqSrc(NotePhase * 6.5).ADSR(5, 700, 0, false, 100, Pow(5), Pow(3), Pow(5)).build(), 0.308)
                .ADSR(5, 1500, 0, false, 100, Pow(5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::PERCUSSIVE_AGOGO:
            return AmpBuilder()
                .src(mksp<NoiseSrc>())
                .add(mksp<SquareWave>())
                .add(ConstFreq(mksp<SquareWave>(), NotePhase * (1243.0 / 529.0)))
                .biquadEnvGroup(DSPGroupBuilder::TYPE_CHAIN, BiquadEnvFilterGroupArgBuilder()
                                                                 .add(FilterPassType::BELL, NoteFreqAmp, 30, 90)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (1243.0 / 529.0), 30, 30)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (1752.0 / 529.0), 30, 20)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (2182.0 / 529.0), 30, 20)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (2526.0 / 529.0), 30, 30)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (2582.0 / 529.0), 30, 30)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (3667.0 / 529.0), 30, 30)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (4032.0 / 529.0), 30, 30)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (5095.0 / 529.0), 30, 30)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (6207.0 / 529.0), 30, 30)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (7451.0 / 529.0), 30, 30)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (8688.0 / 529.0), 30, 30)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (9347.0 / 529.0), 30, 30)
                                                                 .add(FilterPassType::HIGHPASS, NoteFreqAmp * (2000.0 / 529.0), 0.5, 0)
                                                                 .add(FilterPassType::LOWPASS, NoteFreqAmp * (8000.0 / 529.0), 0.5, 0))
                .mul(0.01)
                .AHDSR(1, 10, 1, 1, false, 1000, Pow(5), Pow(5), Pow(10))
                .build();
        case MIDIFile::Instruments::PERCUSSIVE_STEEL_DRUMS:
            return AmpBuilder()
                .src(
                    mksp<SineWaveTable>(269.53125, Array<SineWTArg>({SineWTArg{269.53125, 1.0}, SineWTArg{363.28125, 0.07235363857701663}, SineWTArg{398.4375, 0.12799743578985023},
                                                                     SineWTArg{433.59375, 0.08737175770435823}, SineWTArg{515.625, 0.6206402594994691}, SineWTArg{539.0625, 0.3597885911495093},
                                                                     SineWTArg{597.65625, 0.08264700342927812}, SineWTArg{656.25, 0.7188440200746729}, SineWTArg{785.15625, 0.3795586131241527},
                                                                     SineWTArg{855.46875, 0.011978267525183701}, SineWTArg{914.0625, 0.07184674145688824}, SineWTArg{1054.6875, 0.22712185759377435},
                                                                     SineWTArg{1171.875, 0.051998250533269966}, SineWTArg{1312.5, 0.030940107100424292}, SineWTArg{4464.84375, 0.012544763401347499}})))
                .biquadEnv(AmpBuilder().src(ConstAmp(60)).ADSR(30, 1, 1, true, 100, Line(), Line(), Line()).add(ConstAmp(60)).build(), ConstAmp(1), FilterPassType::LOWPASS)
                .AHDSR(30, 50, 180, 0.3, false, 630, Pow(-5), Pow(5), Pow(5))
                .build();
        case MIDIFile::Instruments::PERCUSSIVE_WOODBLOCK:
            return AmpBuilder()
                .src(mksp<NoiseSrc>())
                .biquadEnvGroup(DSPGroupBuilder::TYPE_CHAIN, BiquadEnvFilterGroupArgBuilder()
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (548.0 / 548.0), 10, 40)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (612.0 / 548.0), 10, 40)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (825.0 / 548.0), 15, 15)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (1216.0 / 548.0), 15, 40)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (1337.0 / 548.0), 15, 40)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (1727.0 / 548.0), 10, 15)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (2166.0 / 548.0), 5, 15)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (2417.0 / 548.0), 15, 25)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (2923.0 / 548.0), 15, 30)
                                                                 .add(FilterPassType::BELL, NoteFreqAmp * (3408.0 / 548.0), 15, 30)
                                                                 .add(FilterPassType::LOWPASS, NoteFreqAmp * (10000.0 / 548.0), 0.5, 0))
                .mul(0.01)
                .AHDSR(1, 10, 1, 1, false, 1000, Pow(5), Pow(5), Pow(20))
                .build();
        case MIDIFile::Instruments::PERCUSSIVE_TAIKO_DRUM:
            return SimpleDrumSet::tom(sampleRate, 0.5);
        case MIDIFile::Instruments::PERCUSSIVE_MELODIC_TOM:
            return SimpleDrumSet::tom(sampleRate);
        case MIDIFile::Instruments::PERCUSSIVE_SYNTH_DRUM:
            return AmpBuilder().src(mksp<SineWave>()).drum(4, 0.5, 0.5, SimpleDrumAmp::MODE_NOTE_RATIO, Pow(-3)).ADSR(5, 7, 1, false, 500, Pow(-5), Pow(5), Pow(5)).build();
        case MIDIFile::Instruments::PERCUSSIVE_REVERSE_CYMBAL:
            return AmpBuilder(mksp<CymbalOsc>(NoteFreqAmp * (1 / 800.0), IntArray{305, 444, 558, 630, 794, 824, 1136})).ADSR(2000, 5, 1, false, 2000, Pow(2), Pow(2), Pow(2)).build();
        case MIDIFile::Instruments::EFFECTS_GUITAR_FRET_NOISE:
            // 换把杂音 = 手指在缠绕弦上滑动，三个部分：
            //  1) 缠绕的弦包络：决定摩擦点的亮暗（棱纹一颗颗从手指下过去），是激励的粗糙感来源
            //  2) 手的加速/减速包络：S 形，先加速后减速，乘到 freqSynth 上
            //  3) 带反馈的可变延迟线：KarplusStrong，alpha 就是反馈量，延迟长度跟着 freqSynth 变
            //     => 手滑得快时共振腔变短（音高升高），减速时又落回来
            return AmpBuilder()
                .src(mksp<FreqModAmp>(KarplusStrongBuilder().alpha(0.97).burst(getFretFriction(sampleRate, getFretWindEnvelope())).build(), getFretHandEnvelope(), 0.5))
                .mul(1.8)
                // 持续摩擦的底噪：延迟线自己会衰减，靠它把"吱——"续上
                .addMul(getFretFriction(sampleRate, getFretWindEnvelope()), 0.45)
                // 一次性（oneshot）：按下就滑完这一下，衰减到 0 后音符自己结束，
                // 按键按着不放也不会一直响（canSustain=false + 衰减到 0）
                .ADSR(6, 900, 0, false, 250, Pow(3), Pow(3), Pow(3))
                .build();
        case MIDIFile::Instruments::EFFECTS_BREATH_NOISE:
            // 呼吸声 = 气流噪声经过"会动"的共振峰（声道形状）：
            // 呼气时嘴巴张开，共振峰从高往低扫。三个共振峰并联相加（串联会互相衰减到几乎没声），
            // 高频再用高通架削掉，所以不是白噪声
            return AmpBuilder()
                // F1：约 780Hz -> 320Hz（主要的"哈"）
                .src(mksp<NoiseSrc>())
                .iir(ButterworthParams{FilterPassType::LOWPASS, 0, 4000.0, sampleRate, 2})
                .biquadEnv(AmpBuilder().src(ConstAmp(79)).add(AmpBuilder().src(ConstAmp(-15)).mul(mksp<TimeEnvelop>(1100, Pow(2))).build()).build(), ConstAmp(6.0), FilterPassType::BANDPASS)
                .mul(1.6)
                // F2：约 1900Hz -> 1100Hz（并联）
                .addMul(AmpBuilder()
                            .src(mksp<NoiseSrc>())
                            .biquadEnv(AmpBuilder().src(ConstAmp(94)).add(AmpBuilder().src(ConstAmp(-9)).mul(mksp<TimeEnvelop>(950, Pow(3))).build()).build(), ConstAmp(4.0), FilterPassType::BANDPASS)
                            .mul(0.8)
                            .build(),
                        1.0)
                // F3：约 3kHz 的轻"气声"（并联）
                .addMul(AmpBuilder().src(mksp<NoiseSrc>()).biquadEnv(ConstAmp(3000), ConstAmp(3.0), FilterPassType::BANDPASS).mul(0.35).build(), 1.0)
                // 削掉白噪声的"嘶嘶"
                .biquad(RBJParams{FilterPassType::HIGHSHELF, 3500, sampleRate, 0.7, -12})
                // 气流的抖动
                .am(mksp<SineWave>(), 0.25, 5.5)
                .ADSR(120, 0, 1, true, 400, Pow(2), Pow(2), Pow(2))
                .build();
        case MIDIFile::Instruments::EFFECTS_SEASHORE:
            return AmpBuilder()
                .src(mksp<NoiseSrc>())
                .iir(ButterworthParams{FilterPassType::BANDPASS, 103.3, 4060.0, sampleRate, 1})
                .biquadEnv(AmpBuilder().src(ConstAmp(50)).ADSR(500, 0, 1, true, 1500, Pow(5), Pow(5), Pow(3)).add(ConstAmp(70)).build(), ConstAmp(1), FilterPassType::LOWPASS)
                .ADSR(1500, 1500, 0, false, 1500, Pow(3), Pow(3), Pow(3))
                .build();
        case MIDIFile::Instruments::EFFECTS_BIRD_TWEET:
            // 鸟鸣：用琶音器一声一声地"起音"出短促的啁啾（不是一条连续的音），
            // 每声啁啾的振荡器外面套一个随机游走模块，音高会自己游走 => 像真鸟而不是节拍器
            return AmpBuilder()
                .src(mksp<ArpeggiatorTrigger>(AmpBuilder()
                                                  // 第一只鸟：上滑啁啾，音高随机游走
                                                  .src(mksp<SimpleDrumAmp>(mksp<RandomWalkMod>(mksp<SineWave>(), 1.5f, 0.25f, 6.0f, 0x1234u), 5.0, 11.0, 0.06f, SimpleDrumAmp::MODE_NOTE_RATIO, Pow(2)))
                                                  .am(mksp<SineWave>(), 0.8, 22)
                                                  .biquad(RBJParams{FilterPassType::BELL, 3000, sampleRate, 0.8, 8})
                                                  .mul(0.5)
                                                  .ADSR(2, 90, 0, false, 40, Pow(3), Pow(2), Pow(3))
                                                  .build(),
                                              IntArray{0, 4, 7, 2}, 4.5))
                // 第二只鸟：下滑啁啾，音高与节奏都不同 => 两只鸟在对唱
                .addMul(
                    mksp<ArpeggiatorTrigger>(AmpBuilder()
                                                 .src(mksp<SimpleDrumAmp>(mksp<RandomWalkMod>(mksp<TriWave>(), 2.5f, 0.45f, 3.0f, 0x4321u), 11.0, 6.0, 0.09f, SimpleDrumAmp::MODE_NOTE_RATIO, Pow(2)))
                                                 .am(mksp<SineWave>(), 0.9, 18)
                                                 .biquad(RBJParams{FilterPassType::BELL, 2200, sampleRate, 0.8, 6})
                                                 .mul(0.4)
                                                 .ADSR(2, 120, 0, false, 50, Pow(3), Pow(2), Pow(3))
                                                 .build(),
                                             IntArray{0, 3, 8, 5}, 3.1),
                    1.0)
                .mul(0.15)
                .ADSR(5, 0, 1, true, 80, Pow(3), Pow(2), Pow(3))
                .build();
        case MIDIFile::Instruments::EFFECTS_TELEPHONE_RING:
            // 来电铃 = 大调琶音（do-mi-so-do-so-mi），纯正弦，+12 半音落在电话的频段里
            // 每 1/6s 一个音，6 个音正好 1s；门闩的响铃段也是 1s，两者严格同周期
            return AmpBuilder()
                .src(mksp<ArpeggiatorMod>(getTelephoneRingTone(sampleRate), IntArray{0, 5}, 35))
                .mul(mksp<MultiStageEnvelope>(getIncomingRingPattern()))
                .ADSR(1, 150, 1, true, 150, Pow(5), Pow(3), Pow(5))
                .build();
        case MIDIFile::Instruments::EFFECTS_HELICOPTER:
            // 直升机 = 主旋翼的低频"咣咣"斩波 + 宽频气流 + 涡轮的高频啸叫 + 叶片拍打
            // （只做低频会听起来像远处的鼓声，涡轮的高频才是直升机的特征）
            return AmpBuilder()
                // 旋翼切风：宽频气流被 12Hz 主旋翼、24Hz 尾桨斩波
                .src(mksp<NoiseSrc>())
                .iir(ButterworthParams{FilterPassType::BANDPASS, 120, 7000.0, sampleRate, 2})
                .biquad(RBJParams{FilterPassType::BELL, 1400, sampleRate, 0.8, 5})
                .biquad(RBJParams{FilterPassType::HIGHSHELF, 3000, sampleRate, 0.7, 4})
                .am(mksp<SineWave>(), 0.85, 12)                                          // 主旋翼 12Hz
                .mul(AmpBuilder(mksp<SineWave>()).freqSrc(24).mul(0.25).add(1).build())  // 尾桨 24Hz
                // 涡轮：高频窄带噪声（啸叫的"沙"）
                .addMul(AmpBuilder()
                            .src(mksp<NoiseSrc>())
                            .iir(ButterworthParams{FilterPassType::BANDPASS, 2000, 6500.0, sampleRate, 2})
                            .biquad(RBJParams{FilterPassType::BELL, 3400, sampleRate, 1.2, 9})
                            .mul(1.0)
                            .build(),
                        1.0)
                // 涡轮音调：隐约的高频啸叫
                .addMul(ConstFreq(mksp<SineWave>(), 1760), 0.12)
                // 叶片拍打：低频冲击
                .addMul(AmpBuilder().src(mksp<SimpleDrumAmp>(mksp<SineWave>(), 110, 42, 0.09f)).am(mksp<SineWave>(), 0.6, 12).mul(0.5).build(), 1.0)
                .mul(0.22)
                .ADSR(400, 0, 1, true, 400, Pow(2), Pow(2), Pow(2))
                .build();
        case MIDIFile::Instruments::EFFECTS_APPLAUSE:
            // 掌声 = 一群手的"啪"。之前像白噪声是因为每一下都一样响、一样音色、一样间隔。
            //  1) NoteVolBalance 按 id 查表 => 每一下拍手响度都不同（有强有弱）
            //  2) getApplauseClap 里的带通中心也由 id 决定 => 每一下音色都不同
            //  3) 三串拍手用不成比例的速率触发，周期互不同步 => 像人群而不是节拍器
            return AmpBuilder()
                .src(mksp<NoteVolBalance>(mksp<ArpeggiatorTrigger>(getApplauseClap(sampleRate), IntArray{0, 4, 9, 13, 2}, 9.0), getApplauseVolumes()))
                .add(mksp<NoteVolBalance>(mksp<ArpeggiatorTrigger>(getApplauseClap(sampleRate), IntArray{3, 11, 6, 15, 7}, 6.7), getApplauseVolumes()))
                .add(mksp<NoteVolBalance>(mksp<ArpeggiatorTrigger>(getApplauseClap(sampleRate), IntArray{5, 1, 8, 12, 14}, 11.3), getApplauseVolumes()))
                // 人群的空气声：很轻，只用来把拍手黏在一起（放大就变成白噪声了）
                .addMul(AmpBuilder()
                            .src(mksp<NoiseSrc>())
                            .iir(ButterworthParams{FilterPassType::BANDPASS, 300, 2200.0, sampleRate, 2})
                            .biquad(RBJParams{FilterPassType::HIGHSHELF, 3500, sampleRate, 0.7, -12})
                            .mul(0.22)
                            .ADSR(300, 0, 1, true, 500, Pow(2), Pow(2), Pow(2))
                            .build(),
                        1.0)
                .mul(mksp<MultiStageEnvelope>(getApplausePattern()))
                .mul(0.95)
                .ADSR(60, 0, 0.95, true, 600, Pow(3), Pow(2), Pow(3))
                .build();
        case MIDIFile::Instruments::EFFECTS_GUNSHOT:
            // 枪声 = 冲击波"啪" + 低频压力波"炸" + 环境余响"轰"，全部用噪声成型。
            // 一旦用正弦扫频（上一版的 190Hz->45Hz）就变成鼓声，那是上一版的问题
            return AmpBuilder()
                // 环境/枪管余响（原音色的"轰"：mean 滤波的梳状共鸣，2.1s 慢慢变强）
                .src(AmpBuilder().src(mksp<NoiseSrc>()).addMul(ConstFreq(mksp<SquareWave>(), 51), 0.1).mean(mksp<TimeEnvelop>(2100, Pow(-4)), 130).build())
                // 低频压力波：260Hz 低通噪声 + 低架提升，110ms 衰减 => "炸"但不带音高
                .addMul(AmpBuilder()
                            .src(mksp<NoiseSrc>())
                            .iir(ButterworthParams{FilterPassType::LOWPASS, 0, 260.0, sampleRate, 2})
                            .biquad(RBJParams{FilterPassType::LOWSHELF, 110, sampleRate, 0.7, 9})
                            .mul(4.5)
                            .ADSR(0.5, 110, 0, false, 60, Pow(5), Pow(2), Pow(5))
                            .build(),
                        1.0)
                // 中频枪管共鸣：短促的带通瞬态（比高 Q 铃振"实"，不金属）
                .addMul(AmpBuilder()
                            .src(mksp<NoiseSrc>())
                            .iir(ButterworthParams{FilterPassType::BANDPASS, 600, 3000.0, sampleRate, 2})
                            .mul(3.5)
                            .ADSR(0.5, 40, 0, false, 20, Pow(5), Pow(2), Pow(5))
                            .build(),
                        1.0)
                // 冲击波"啪"：0.5ms 的全频瞬态，越短越炸
                .addMul(AmpBuilder().src(mksp<NoiseSrc>()).biquad(RBJParams{FilterPassType::HIGHSHELF, 2500, sampleRate, 0.7, 10}).mul(6.0).ADSR(0.5, 5, 0, false, 2, Pow(5), Pow(3), Pow(5)).build(),
                        1.0)
                // 软削波：把峰值压平，得到"炸"的冲击感
                .arctanDistortion(1.6, 1.5, 0.95)
                .ADSR(2, 0, 0, false, 2000, Pow(5), Pow(5),
                      mksp<GraphInterpolator>(std::initializer_list<double>{0, 0,     0.15, 0.00001, 0.35, 0.001, 0.65, 0.01,  0.75, 0.1,   0.85, 0.3,   0.964, 1, 0.965,
                                                                            0, 0.974, 1,    0.975,   0,    0.984, 1,    0.985, 0,    0.994, 1,    0.995, 0,     1, 1}))
                .build();
        default:
            return nullptr;
    }
}
NoteProcPtr SimpleMIDIInstrument::getDrumSet(s_bank_id bank, u_sample_rate sampleRate) { return mksp<SimpleDrumSet>(); }
