#pragma once
#include <atomic>
#include <cstdint>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "SimpleSynth.h"

namespace yzrilyzr_simplesynth {
class IMixer;
class MixerSequence;
class ChannelEvent;
/*
 * 回调显示数据：
 * 示例：可以给五线谱 / 简谱显示提供与播放进度同步的数据。
 *
 * 该回调在发送线程（worker）触发：每当有音符事件被实际发送时立即触发，
 * 空闲时每约 20ms 触发一次以平滑推进进度条。positionMs 为发送端播放时钟位置。
 */
struct SequenceDisplayData {
    // 当前播放位置（毫秒）。
    u_time_ms_f positionMs = 0;
    // 序列总时长（毫秒）。
    u_time_ms_f durationMs = 0;
    // 本帧是否播放完毕（整个序列结束，非循环停止）。
    bool finished = false;
    // 单个音符事件（本帧内实际发送到合成器的，用于高亮音符）。
    struct NoteChange {
        s_midichannel_id channel;  // MIDI 通道
        s_note_id note;            // MIDI 音符号
        s_note_vel velocity;       // 力度 0~1
        uint8_t type;              // EventType::NOTE_ON / NOTE_OFF / NOTE_PRESSURE ...
    };
    // 本帧音符事件数组（仅在回调期间有效）。
    const NoteChange* changes = nullptr;
    u_index changeCount = 0;
};
typedef void (*DisplayCallback)(void* userData, const SequenceDisplayData& data);
/*
 * 序列发送器
 * 可以管理多个序列，并无缝平滑切换
 * 管理通道音量（动态通道音量，受管模式忽略CC的音量）
 * 支持循环点设置（无限无缝循环发送序列）
 *
 * 注意精度受限于合成器的缓冲区大小。
 */
EBCLASS(SequenceSender) {
   private:
    struct SequenceData {
        yzrilyzr_lang::String name;
        u_sp<MixerSequence> seq;
        u_time_ms fadeInCurrentTime;
        u_time_ms fadeOutCurrentTime;
    };
    std::unordered_map<yzrilyzr_lang::String, SequenceData> sequences;
    SequenceData currentSequence;

    std::thread workerThread;
    std::atomic<bool> running{false};
    std::atomic<bool> stopRequested{false};
    yzrilyzr_lang::String activeSeqName;  // 当前活动序列

    u_sp<IMixer> mixer;
    void workerFunction();

    // ---- 播放时钟（steady_clock 毫秒） ----
    std::atomic<bool> playing{false};
    std::atomic<u_time_ms_f> positionMs{0};  // 时钟基点位置（毫秒）
    std::atomic<int64_t> playStartNs{0};     // 时钟基点（steady_clock ns）

    // ---- 时间轴（当前序列展平后的事件列表） ----
    struct TimelineEvent {
        u_time_ms_f timeMs;
        ChannelEvent* event;  // 指向序列内事件（非拥有）
        bool isLoopPoint;
    };
    mutable std::mutex timelineLock;
    std::vector<TimelineEvent> timeline;
    u_index timelineCursor = 0;
    u_time_ms_f loopPointMs = 0;  // 循环点（NRPN::GROUP_LOOP_POINT，默认 0）

    // ---- 播放状态 ----
    std::atomic<bool> loopEnabled{false};
    std::atomic<bool> playFinished{false};     // 播放结束标志（回调消费一次）
    std::unordered_set<uint32_t> activeNotes;  // 正在发声的音符 (channel<<8|note)

    // ---- 序列切换淡入淡出（worker 内非阻塞执行） ----
    struct SwitchRequest {
        bool active = false;
        bool fadingIn = false;
        yzrilyzr_lang::String target;
        u_time_ms_f fadeOutMs = 0;
        u_time_ms_f fadeInMs = 0;
        int64_t startNs = 0;
    };
    SwitchRequest switchReq;
    u_time_ms_f currentGroupVolume = 1;  // 当前整组音量（0~1）

    // ---- 显示回调 ----
    DisplayCallback displayCallback = nullptr;
    void* displayUserData = nullptr;
    std::mutex displayMutex;
    std::vector<SequenceDisplayData::NoteChange> pendingChanges;

    void rebuildTimelineLocked();
    u_index firstIndexAtOrAfterLocked(u_time_ms_f posMs) const;
    u_time_ms_f getPlayPositionMs() const;
    void handleSwitchLocked();
    void cutActiveNotesLocked();
    void pushDisplayChange(ChannelEvent * ev);
    void fireDisplayCallback();
    void setGroupVolume(u_time_ms_f vol);

   public:
    SequenceSender();
    ~SequenceSender();

    // 添加序列，一次可以添加多个序列。每个序列一组，互不影响
    void addSequence(const yzrilyzr_lang::String& name, u_sp<MixerSequence> seq);
    // 移除序列
    void removeSequence(const yzrilyzr_lang::String& name);
    // 清除全部序列
    void clearSequence();

    // 拖动当前活动序列的进度条
    void seek(u_time_ms pos);

    // 在序列之间平滑切换。淡出仅影响整组通道音量
    void switchSequence(const yzrilyzr_lang::String& name, u_time_ms fadeout, u_time_ms fadein);
    // 设置发送目标
    void setMixer(u_sp<IMixer> mixer);

    // 设置循环启用状态。循环需要读取序列的NRPN一次标记作为循环点，否则不循环。NRPN::GROUP_LOOP_POINT
    void setLoopEnable(bool val);

    // 设置当前活动序列的通道音量
    void setChannelVolume(s_midichannel_id id, u_normal_01 vol);

    void start();      // 开始发送（从当前进度继续；stop() 后从 0 开始）
    void pause();      // 暂停发送
    void stop();       // 停止发送，并重置进度，保留延音
    void forceStop();  // 停止发送，并重置进度，再发送一个 MIDIFile::CC::RESET_MUTE_ALL_NOTES 截断延音

    /// 设置发送回调：返回音符事件与同步进度，供五线谱/简谱显示使用。
    void setCallback(DisplayCallback callback, void* userData);

    /// 当前播放位置（毫秒）。
    u_time_ms_f getPositionMs() const;
    /// 当前序列总时长（毫秒）。
    u_time_ms_f getDurationMs() const;
    bool isPlaying() const;
};
}  // namespace yzrilyzr_simplesynth