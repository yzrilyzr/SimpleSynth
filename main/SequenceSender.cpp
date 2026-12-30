#include "SequenceSender.h"

#include <algorithm>
#include <chrono>
#include <cmath>

#include "Mixer.h"
#include "MixerSequence.h"
#include "NRPN.h"
#include "events/ChannelEvent.h"
#include "interface/IMixer.h"
#include "util/MIDIFile.h"

using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_util;

inline int64_t steadyNowNs() { return std::chrono::steady_clock::now().time_since_epoch().count(); }

SequenceSender::SequenceSender() {}

SequenceSender::~SequenceSender() {
    stopRequested = true;
    if (workerThread.joinable()) workerThread.join();
}

void SequenceSender::addSequence(const String& name, u_sp<MixerSequence> seq) {
    if (!seq) return;
    std::lock_guard<std::mutex> lock(timelineLock);
    sequences[name] = SequenceData{name, seq, 0, 0};
    if (!currentSequence.seq) {
        currentSequence = sequences[name];
        activeSeqName = name;
        rebuildTimelineLocked();
    }
}

void SequenceSender::removeSequence(const String& name) {
    std::lock_guard<std::mutex> lock(timelineLock);
    sequences.erase(name);
    if (activeSeqName == name) {
        activeSeqName = "";
        currentSequence = SequenceData();
        timeline.clear();
        timelineCursor = 0;
        loopPointMs = 0;
        activeNotes.clear();
    }
}

void SequenceSender::clearSequence() {
    std::lock_guard<std::mutex> lock(timelineLock);
    sequences.clear();
    currentSequence = SequenceData();
    activeSeqName = "";
    timeline.clear();
    timelineCursor = 0;
    loopPointMs = 0;
    activeNotes.clear();
}

void SequenceSender::setMixer(u_sp<IMixer> m) { mixer = m; }

void SequenceSender::seek(u_time_ms pos) {
    std::lock_guard<std::mutex> lock(timelineLock);
    // 先关闭所有已发声音符（避免跳转后残留旧音符）
    cutActiveNotesLocked();
    positionMs.store((u_time_ms_f)pos);
    if (playing.load()) playStartNs.store(steadyNowNs());
    timelineCursor = firstIndexAtOrAfterLocked((u_time_ms_f)pos);
}

void SequenceSender::switchSequence(const String& name, u_time_ms fadeout, u_time_ms fadein) {
    auto it = sequences.find(name);
    if (it == sequences.end() || !it->second.seq) return;
    std::lock_guard<std::mutex> lock(timelineLock);
    switchReq = SwitchRequest{true, false, name, (u_time_ms_f)fadeout, (u_time_ms_f)fadein, steadyNowNs()};
    activeSeqName = name;
}

void SequenceSender::setLoopEnable(bool val) { loopEnabled.store(val); }

void SequenceSender::setChannelVolume(s_midichannel_id id, u_normal_01 vol) {
    if (!mixer) return;
    u_index v = (u_index)(vol * 127.0f);
    mixer->sendInstantEvent(mkup<ChannelControl>(id, MIDIFile::CC::VOLUME, (uint32_t)v));
}

void SequenceSender::start() {
    if (!workerThread.joinable()) {
        stopRequested = false;
        workerThread = std::thread(&SequenceSender::workerFunction, this);
    }
    if (!playing.load()) {
        playStartNs.store(steadyNowNs());
        playing.store(true);
    }
    running.store(true);
}

void SequenceSender::pause() {
    if (playing.load()) {
        positionMs.store(getPlayPositionMs());
        playing.store(false);
    }
}

void SequenceSender::stop() {
    pause();
    {
        std::lock_guard<std::mutex> lock(timelineLock);
        positionMs.store(0);
        timelineCursor = 0;
        // 保留延音：不发送任何 NoteOff / Reset
    }
    running.store(false);
}

void SequenceSender::forceStop() {
    stop();
    if (mixer) {
        for (s_midichannel_id ch = 0; ch < 16; ch++) {
            mixer->sendInstantEvent(mkup<ChannelControl>(ch, MIDIFile::CC::RESET_MUTE_ALL_NOTES, 0));
        }
    }
}

void SequenceSender::setCallback(DisplayCallback callback, void* userData) {
    displayCallback = callback;
    displayUserData = userData;
}

u_time_ms_f SequenceSender::getPlayPositionMs() const {
    if (!playing.load()) return positionMs.load();
    int64_t elapsed = steadyNowNs() - playStartNs.load();
    return positionMs.load() + (u_time_ms_f)(elapsed / 1000000.0);
}

u_time_ms_f SequenceSender::getPositionMs() const { return getPlayPositionMs(); }

u_time_ms_f SequenceSender::getDurationMs() const {
    u_sp<MixerSequence> seq;
    {
        std::lock_guard<std::mutex> lock(timelineLock);
        seq = currentSequence.seq;
    }
    return seq ? (u_time_ms_f)(seq->getDuration() * 1000.0) : 0;
}

bool SequenceSender::isPlaying() const { return playing.load(); }

void SequenceSender::rebuildTimelineLocked() {
    timeline.clear();
    timelineCursor = 0;
    loopPointMs = 0;
    activeNotes.clear();
    if (!currentSequence.seq) return;

    for (auto& entry : currentSequence.seq->channelEvents) {
        for (auto& ew : entry.second) {
            ChannelEvent* ev = ew.event.get();
            timeline.push_back(TimelineEvent{(u_time_ms_f)(ev->startAtTime * 1000.0), ev, false});
        }
    }
    std::stable_sort(timeline.begin(), timeline.end(), [](const TimelineEvent& a, const TimelineEvent& b) { return a.timeMs < b.timeMs; });

    // 扫描循环点标记（NRPN::GROUP_LOOP_POINT），值为 0 表示不启用循环
    for (auto& te : timeline) {
        if (te.event->getType() == EventType::CHANNEL_CONTROL) {
            auto* cc = static_cast<ChannelControl*>(te.event);
            if (cc->control == NRPN::GROUP_LOOP_POINT && cc->value > 0) te.isLoopPoint = true;
        }
    }
}

u_index SequenceSender::firstIndexAtOrAfterLocked(u_time_ms_f posMs) const {
    auto it = std::lower_bound(timeline.begin(), timeline.end(), posMs, [](const TimelineEvent& a, u_time_ms_f v) { return a.timeMs < v; });
    return (u_index)std::distance(timeline.begin(), it);
}

void SequenceSender::handleSwitchLocked() {
    if (!switchReq.active) return;
    int64_t now = steadyNowNs();
    if (!switchReq.fadingIn) {
        // 淡出阶段
        u_time_ms_f elapsed = (u_time_ms_f)((now - switchReq.startNs) / 1000000.0);
        u_time_ms_f dur = switchReq.fadeOutMs > 0 ? switchReq.fadeOutMs : 0;
        u_time_ms_f progress = dur > 0 ? (elapsed / dur) : 1.0f;
        if (progress > 1.0f) progress = 1.0f;
        setGroupVolume(1.0f - progress);
        if (progress >= 1.0f) {
            // 淡出完成 → 切换序列，截断旧序列残留音符（此时音量已为 0，无爆音）
            auto it = sequences.find(switchReq.target);
            if (it != sequences.end()) {
                currentSequence = it->second;
                rebuildTimelineLocked();
                positionMs.store(0);
                playStartNs.store(steadyNowNs());
            }
            switchReq.fadingIn = true;
            switchReq.startNs = steadyNowNs();
        }
    } else {
        // 淡入阶段
        u_time_ms_f elapsed = (u_time_ms_f)((now - switchReq.startNs) / 1000000.0);
        u_time_ms_f dur = switchReq.fadeInMs > 0 ? switchReq.fadeInMs : 0;
        u_time_ms_f progress = dur > 0 ? (elapsed / dur) : 1.0f;
        if (progress > 1.0f) progress = 1.0f;
        setGroupVolume(progress);
        if (progress >= 1.0f) switchReq.active = false;
    }
}

void SequenceSender::cutActiveNotesLocked() {
    if (!mixer) {
        activeNotes.clear();
        return;
    }
    for (uint32_t key : activeNotes) {
        s_midichannel_id ch = (s_midichannel_id)(key >> 8);
        s_note_id note = (s_note_id)(key & 0xFF);
        mixer->sendInstantEvent(mkup<NoteOff>(ch, note, 0));
    }
    activeNotes.clear();
}

void SequenceSender::setGroupVolume(u_time_ms_f vol) {
    if (vol < 0) vol = 0;
    if (vol > 1) vol = 1;
    if (std::abs(vol - currentGroupVolume) < 0.001f) return;
    currentGroupVolume = vol;
    if (!mixer || !currentSequence.seq) return;
    for (auto& entry : currentSequence.seq->channelEvents) {
        s_midichannel_id ch = entry.first;
        mixer->sendInstantEvent(mkup<ChannelControl>(ch, MIDIFile::CC::VOLUME, (uint32_t)(vol * 127.0f)));
    }
}

void SequenceSender::pushDisplayChange(ChannelEvent* ev) {
    uint8_t et = ev->getType();
    if (et != EventType::NOTE_ON && et != EventType::NOTE_OFF && et != EventType::NOTE_PRESSURE) return;
    s_note_id note = 0;
    s_note_vel vel = 0;
    switch (et) {
        case EventType::NOTE_ON: {
            auto* n = static_cast<NoteOn*>(ev);
            note = n->id;
            vel = n->velocity;
            break;
        }
        case EventType::NOTE_OFF: {
            auto* n = static_cast<NoteOff*>(ev);
            note = n->id;
            vel = n->velocity;
            break;
        }
        case EventType::NOTE_PRESSURE: {
            auto* n = static_cast<NotePressure*>(ev);
            note = n->id;
            vel = n->velocity;
            break;
        }
    }
    std::lock_guard<std::mutex> lock(displayMutex);
    pendingChanges.push_back(SequenceDisplayData::NoteChange{ev->channelID, note, vel, et});
}

void SequenceSender::fireDisplayCallback() {
    if (displayCallback == nullptr) {
        std::lock_guard<std::mutex> lock(displayMutex);
        pendingChanges.clear();
        return;
    }
    std::vector<SequenceDisplayData::NoteChange> changes;
    {
        std::lock_guard<std::mutex> lock(displayMutex);
        changes.swap(pendingChanges);
    }
    SequenceDisplayData d;
    d.positionMs = getPlayPositionMs();
    d.durationMs = getDurationMs();
    d.finished = playFinished.exchange(false);
    d.changes = changes.data();
    d.changeCount = (u_index)changes.size();
    displayCallback(displayUserData, d);
}

void SequenceSender::workerFunction() {
    int64_t lastCallbackNs = 0;
    bool needCallback = false;
    while (!stopRequested.load()) {
        if (!playing.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            continue;
        }
        {
            std::lock_guard<std::mutex> lock(timelineLock);
            // 序列切换（淡入淡出）
            handleSwitchLocked();

            // 发送所有到点事件
            u_time_ms_f pos = getPlayPositionMs();
            while (timelineCursor < timeline.size() && timeline[timelineCursor].timeMs <= pos) {
                TimelineEvent& te = timeline[timelineCursor];
                if (te.isLoopPoint) {
                    loopPointMs = te.timeMs;
                } else if (mixer) {
                    uint8_t et = te.event->getType();
                    mixer->sendInstantEvent(te.event->clone());
                    pushDisplayChange(te.event);
                    if (et == EventType::NOTE_ON) {
                        auto* no = static_cast<NoteOn*>(te.event);
                        activeNotes.insert(((uint32_t)(no->channelID & 0xFF) << 8) | (uint32_t)(no->id & 0xFF));
                    } else if (et == EventType::NOTE_OFF) {
                        auto* no = static_cast<NoteOff*>(te.event);
                        activeNotes.erase(((uint32_t)(no->channelID & 0xFF) << 8) | (uint32_t)(no->id & 0xFF));
                    }
                }
                timelineCursor++;
                needCallback = true;
            }

            // 播放完毕 / 循环
            if (!timeline.empty() && timelineCursor >= timeline.size()) {
                if (loopEnabled.load() && loopPointMs <= pos) {
                    // 循环：截断越界音符，回到循环点
                    cutActiveNotesLocked();
                    positionMs.store(loopPointMs);
                    playStartNs.store(steadyNowNs());
                    timelineCursor = firstIndexAtOrAfterLocked(loopPointMs);
                } else {
                    // 播放结束：标记一次 finished 并复位到开头
                    playFinished.store(true);
                    playing.store(false);
                    positionMs.store(0);
                    timelineCursor = 0;
                }
            }
        }

        // 回调：有事件立即触发；空闲时每约 20ms 触发一次平滑推进进度
        int64_t nowNs = steadyNowNs();
        if (needCallback || (nowNs - lastCallbackNs) >= 20000000) {
            lastCallbackNs = nowNs;
            needCallback = false;
            fireDisplayCallback();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}