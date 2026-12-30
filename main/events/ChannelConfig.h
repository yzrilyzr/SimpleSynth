#pragma once
#include "SimpleSynth.h"
#include "array/Array.hpp"
#include "events/PNData.h"
#include "lang/Boxing.h"

namespace yzrilyzr_interpolator {
class Interpolator;
}
namespace yzrilyzr_dsp {
class DSP3D;
}
namespace yzrilyzr_simplesynth {
class NoteTuning;
class NoteProcessor;
class Note;
class IMixer;
class IChannel;
class ChannelEvent;
class InstrumentProvider;
typedef u_sp<NoteProcessor> NoteProcPtr;

EBCLASS(SharedValue) {
   public:
    float val = 0;
    SharedValue() : val(0) {}
    SharedValue(float v) : val(v) {}
};

/**
 * 组配置可以提供 NoteTuning InstrumentProvider NoteTransponse
 *
 * 覆盖优先级：channelConfig 覆盖 groupConfig 覆盖 globalConfig
 *
 * 组配置修改不影响全局，只影响当前组
 */
EBCLASS(ChannelConfig) {
   private:
    // 只读配置
    NoteProcPtr sp_noteProcessor = nullptr;
    u_sp<yzrilyzr_dsp::DSP3D> sp_dsp3d = nullptr;
    u_sp<InstrumentProvider> sp_instrument = nullptr;
    u_sp<yzrilyzr_interpolator::Interpolator> sp_velocityMap = nullptr;
    // 可变配置
    u_sp<SharedValue> sp_noteTransponse = nullptr;  // 音符转调
    u_sp<NoteTuning> sp_tuning = nullptr;

   public:
    // 基础信息（需要初始化）
    u_sample_rate sampleRate = 0;
    u_time currentTime = 0;
    u_time deltaTime = 0;
    IMixer* mixer = nullptr;
    IChannel* channel = nullptr;
    // 通道信息（需要快照）
    bool Sustain = false;                               // 延音开关
    bool MonoMode = false;                              // 单音模式
    bool Portamento = false;                            // 滑音开关
    bool Legato = false;                                // 连奏模式
    bool Sostenuto = false;                             // 选择性延音
    bool SoftPedal = false;                             // 弱音开关
    bool IsDrumChannel = false;                         // 是否鼓组
    float PortamentoTime = 0.3f;                        // 滑音时间(秒)
    float Modulation = 0.0f;                            // 调制轮总效果[0,1]
    float ModRate = 5.0f;                               // 调制轮速率[0,+)
    float ModDelay = 0.3f;                              // 调制轮延迟[0,+)(秒)
    float ModDepth = 0.5f;                              // 调制深度[0,+)
    float Volume = 0.7f;                                // 通道音量[0,1]
    float Pan = 0.0f;                                   // 通道声像[-1,1]，0居中
    float ChannelPitchBend = 0.0f;                      // 弯音轮[-1,1]
    float PitchBendRange = 2.0f;                        // 弯音轮范围[0,+)(默认2个id)
    float Detune = 0.0f;                                // 失谐效果[0,1]
    float Expression = 1.0f;                            // 表情效果[0,1]
    float Breath = 1.0f;                                // 呼吸效果[0,1]
    float Foot = 1.0f;                                  // 脚踏效果[0,1]
    float FineTune = 0.0;                               // 精调音调(id)
    float CoarseTune = 0.0;                             // 粗调音调(id)
    s_bank_id Bank = -1;                                // 音色库值
    s_program_id Program = -1;                          // 音色程序值（-2自定义，-1空，0-127 midi音色，128鼓组）
    PNData rpn;                                         // RPN参数
    PNData nrpn;                                        // NRPN参数
    bool noteHoldMap[CHANNEL_MAX_NOTE_ID] = {false};    // 音符是否按下映射
    bool sostenutoLock[CHANNEL_MAX_NOTE_ID] = {false};  // 选择性延音锁定状态
    float notePan[CHANNEL_MAX_NOTE_ID] = {0};           // 音符级声像
    uint8_t exclusiveClass[CHANNEL_MAX_NOTE_ID] = {0};  // 音符独占类（互斥发声，会触发forceClose）
    bool enableNotePan = false;                         // 启用音符级声像，启用后 NoteProcessor的postProcess 以及 dsp3d 将无效
    //
    NoteProcessor* noteProcessor = nullptr;
    Note* lastNote = nullptr;  // 上次触发NoteOn的音符
    NoteTuning* tuning = nullptr;
    yzrilyzr_interpolator::Interpolator* velocityMap = nullptr;
    yzrilyzr_dsp::DSP3D* dsp3d = nullptr;
    InstrumentProvider* instrument = nullptr;
    SharedValue* noteTransponse = nullptr;  // 音符转调
    //
    void setContext(IMixer * mixer, IChannel * channel);
    void postInstantEvent(u_up<ChannelEvent> event);
    void setOnlyChannelConfig(const ChannelConfig& other);
    void sostenutoChange();
    void allNotesOff();
    void reset();
    ~ChannelConfig();
    //
   public:
    void setNoteTransponse(u_sp<SharedValue> val);
    void setNoteProcessor(NoteProcPtr val);
    void setInstrumentProvider(u_sp<InstrumentProvider> instr);
    void setNoteTuning(u_sp<NoteTuning> tun);
    void setNoteVelocityMap(u_sp<yzrilyzr_interpolator::Interpolator> val);
    void set3DEffect(u_sp<yzrilyzr_dsp::DSP3D> dsp3d);
    void set(const ChannelConfig& other);
    static u_sp<ChannelConfig> DefaultConfig();
};
}  // namespace yzrilyzr_simplesynth