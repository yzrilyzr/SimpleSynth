#pragma once
#include <future>
#include <memory>
#include <optional>
#include <shared_mutex>
#include <vector>

#include "SimpleSynth.h"
#include "array/Array.hpp"
#include "events/ChannelConfig.h"

namespace yzrilyzr_dsp {
class DSPChain;
class DSP3D;
}  // namespace yzrilyzr_dsp
namespace yzrilyzr_interpolator {
class Interpolator;
}
namespace yzrilyzr_simplesynth {
class IChannel;
class InstrumentProvider;
class NoteTuning;
class ChannelEvent;
class MixerSequence;
EBCLASS(IMixer) {
   protected:
    bool useLimiter = true;          // 是否使用限制器
    bool useEQ = false;              // 是否使用均衡器
    bool channelUseDSP = true;       // 控制通道输出是否使用DSP后处理器
    int8_t synthMode = 0;            // 合成模式
    u_index outputChannelCount = 2;  // 输出通道数，默认立体声 (L, R)
    std::shared_mutex mixLock;
    std::shared_mutex dspLock;
    std::shared_mutex eventLock;
    std::shared_mutex channelLock;
    u_time_f processTime = 0;           // 运行时间（秒）
    ChannelConfig globalChannelConfig;  // 全局配置
    std::optional<std::future<void>> mixFuture;
    int32_t voiceLimit = 2048;           // 全局发声音符限制数
    bool enable_MIDI_CC_EFFECT = false;  // 启用MIDI CC控制效果
    bool enable_MIDI_CC_ADSR = false;    // 启用MIDI CC控制ADSR

   public:
    static constexpr const int8_t MODE_SINGLE_THREAD = 0;  // 单线程
    static constexpr const int8_t MODE_FUTURE = 1;         // 异步多线程
    static constexpr const int8_t MODE_THREAD_POOL = 2;    // 线程池多线程
    static constexpr const char* const DEFAULT_MIDI_CHANNEL_GROUP_NAME = "DefaultMIDIChannelGroup";

    virtual void mix() = 0;   // 同步混合（阻塞）
    virtual void asyncMix();  // 提交异步
    virtual void awaitMix();  // 等待异步（阻塞）

    virtual u_index getBufferSize() const = 0;   // 获取已分配工作缓冲区大小
    virtual void setBufferSize(u_index bs) = 0;  // 设置分配工作缓冲区大小

    virtual u_index getBufferLimit() const = 0;   // 获取实际的工作缓冲区大小
    virtual void setBufferLimit(u_index bs) = 0;  // 设置实际的工作缓冲区大小

    u_index getOutputChannelCount() const;
    virtual u_sample* getOutput(uint32_t chIndex) const = 0;

    virtual std::vector<u_sp<IChannel>> getAllChannels() const = 0;

    bool hasMIDIChannel(s_midichannel_id id);                                                            // 默认组是否有midi通道
    virtual bool hasMIDIChannel(const yzrilyzr_lang::String& group, s_midichannel_id id) = 0;            // 组是否有midi通道
    u_sp<IChannel> getMIDIChannel(s_midichannel_id id);                                                  // 获取默认组的midi通道
    virtual u_sp<IChannel> getMIDIChannel(const yzrilyzr_lang::String& group, s_midichannel_id ch) = 0;  // 获取组的midi通道

    int8_t getSynthMode() const;
    virtual void setSynthMode(int8_t mode, int32_t cores) = 0;  // 设置合成线程模式

    ChannelConfig& getGlobalConfig();

    u_sample_rate getSampleRate() const;
    virtual void setSampleRate(u_sample_rate sr);  // 设置采样率

    virtual void sendInstantEvent(u_up<ChannelEvent> event) = 0;           // 发送立即事件
    virtual void postEvent(u_up<ChannelEvent> event, u_time startAt) = 0;  // 发送安排事件
    virtual void postSequence(const MixerSequence& seq, u_time startDelay, u_time sequenceOffset, const yzrilyzr_lang::String& groupName) = 0;  // 发送序列

    virtual void resetLimiter() = 0;            // 重置主限制器
    virtual u_time getCurrentTime() const = 0;  // 获取运行时间
    virtual u_sp<yzrilyzr_dsp::DSPChain>* getEQ() = 0;
    virtual void reset() = 0;                                  // 全部重置
    virtual bool hasData() = 0;                                // 是否正在合成数据
    virtual u_index getCurrentProcessingNoteCount() = 0;       // 获取正在合成的音符数
    virtual u_index getPostedEventCount() = 0;                 // 获取在安排事件队列的事件数
    virtual s_sample_index getCurrentSampleIndex() const = 0;  // 获取当前采样索引

    void setVoiceLimit(int32_t voiceLimit);  // 设置全局音符数限制（复音限制）
    int32_t getVoiceLimit() const;
    void setUseEQ(bool use);
    bool isUseEQ() const;
    void setUseLimiter(bool use);
    bool isUseLimiter() const;
    void setChannelUseDSP(bool use);
    bool isChannelUseDSP() const;
    u_time_f getProcessTime() const;
    u_time_f getProcessStandardTime() const;
    virtual yzrilyzr_lang::String toString() const override;
    std::shared_mutex& getDSPLock();
    std::shared_mutex& getEventLock();
    std::shared_mutex& getChannelLock();
};
}  // namespace yzrilyzr_simplesynth