#include "Mixer.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <memory>
#include <mutex>
#include <ostream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "NRPN.h"
#include "SimpleSynth.h"
#include "SynthUtil.h"
#include "array/Array.hpp"
#include "dsp/Chorus.h"
#include "dsp/DSP.h"
#include "dsp/DSP3D.h"
#include "dsp/DSPChain.h"
#include "dsp/Freeverb.h"
#include "dsp/Limiter.h"
#include "dsp/Phaser.h"
#include "dsp/Simple3D.h"
#include "dsp/Simple3DDelayer.h"
#include "events/ChannelConfig.h"
#include "events/ChannelEvent.h"
#include "events/Note.h"
#include "events/NoteUpdater.h"
#include "events/PNData.h"
#include "interface/InstrumentProvider.h"
#include "interface/NoteProcessor.h"
#include "interface/NoteTuning.h"
#include "lang/Runtime.h"
#include "lang/System.h"
#include "util/FixedThreadPool.h"
#include "util/MIDIFile.h"
#include "util/Pool2.hpp"
#include "util/Random.h"
#include "util/Util.h"
#include "yzrutil.h"

using namespace yzrilyzr_dsp;
using namespace yzrilyzr_collection;
using namespace yzrilyzr_array;
using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_interpolator;

using namespace yzrilyzr_simplesynth;
NoteTask *NoteTaskPool::newInstance() {
    // System::out->println("Note newinstance");
    return new NoteTask(uniqueID++);
}
void NoteTaskPool::onClear() { uniqueID = 0; }
void NoteTaskPool::onReuse(NoteTask *note) {}
NoteTask::NoteTask(uint8_t uniqueID) : note(uniqueID), data(nullptr) {}
ChannelData::ChannelData(const String &groupName, s_midichannel_id channelID, uint32_t bufSize) {
    this->groupName = groupName;
    this->channelID = channelID;
    cfgSnapshots.resize(bufSize);
    for (u_index i = 0; i < bufSize; ++i) {
        cfgSnapshots[i] = mksp<ChannelConfig>();
        cfgSnapshots[i]->channel = this;
    }

    output[0] = SampleArray(bufSize);
    output[1] = SampleArray(bufSize);
    noteOutput = SampleArray(bufSize);

    dspChain[0] = mksp<DSPChain>();
    dspChain[1] = mksp<DSPChain>();
    //
    Random rand;
    choruser[0] = mksp<Chorus>(mksp<SineOscillator>(0.027, rand.nextDouble()), 30, 0.3, 0);
    choruser[1] = mksp<Chorus>(mksp<SineOscillator>(0.021, rand.nextDouble()), 30, 0.3, 0);
    //
    phaser[0] = mksp<Phaser>(0.5, 2.0, 0.0, 0.3, 4);
    phaser[1] = mksp<Phaser>(0.5, 2.0, 0.0, 0.3, 4);
    //
    reverber[0] = mksp<Freeverb>(0.0);
    reverber[1] = mksp<Freeverb>(0.0);
    // 每通道音量平衡
    limiter[0] = mksp<Limiter>(5, 500, 500, 1.1);
    limiter[1] = mksp<Limiter>(5, 500, 500, 1.1);
    //
    for (u_index i = 0; i < 2; i++) {
        dspChain[i]->add(choruser[i]);
        dspChain[i]->add(phaser[i]);
        dspChain[i]->add(reverber[i]);
    }
    setName(groupName + " #" + std::to_string(channelID));
}
void ChannelData::setSampleRate(u_sample_rate sr) {
    for (u_index i = 0; i < 2; i++) {
        dspChain[i]->init(sr);
        limiter[i]->init(sr);
    }
    if (auto p = getConfig().dsp3d) {
        p->init(sr);
    }
}
Chorus &ChannelData::getChorus(u_index ch) const { return *spsc<Chorus>(choruser[ch]); }
Freeverb &ChannelData::getReverb(u_index ch) const { return *spsc<Freeverb>(reverber[ch]); }
Phaser &ChannelData::getPhaser(u_index ch) const { return *spsc<Phaser>(phaser[ch]); }
void ChannelData::reset() {}
u_sample *ChannelData::getOutput(uint32_t chIndex) const { return output[chIndex]._array; }
ChannelConfig &ChannelData::getConfig() { return *cfgSnapshots[0]; }
Mixer::Mixer(u_index bufferSize) {
    setBufferSize(bufferSize);
    setBufferLimit(bufferSize);
    setSynthMode(MODE_SINGLE_THREAD, -1);
    auto defCfg = ChannelConfig::DefaultConfig();
    getGlobalConfig().set(*defCfg);
    getGlobalConfig().mixer = this;
    // 长时自动增益设置
    nonDrumSetLimiter[0] = mksp<Limiter>(5, 500, 2000, 1.0);
    nonDrumSetLimiter[1] = mksp<Limiter>(5, 500, 2000, 1.0);
    // 长时自动增益设置
    drumSetLimiter[0] = mksp<Limiter>(5, 500, 500, 1.5);
    drumSetLimiter[1] = mksp<Limiter>(5, 500, 500, 1.5);
    // 主输出限幅设置
    masterLimiter[0] = mksp<Limiter>(1, 500, 2000, 0.9);
    masterLimiter[1] = mksp<Limiter>(1, 500, 2000, 0.9);
    finalEQ[0] = mksp<DSPChain>();
    finalEQ[1] = mksp<DSPChain>();
}
Mixer::~Mixer() { delete threadPool; }
void Mixer::mix() {
    u_time t = (u_time)System::nanoTime();

    // 0. 全局锁保护整个mix过程
    std::unique_lock<std::shared_mutex> mLock(mixLock);

    // 1. 准备基本参数
    u_sample_rate sampleRate = getSampleRate();
    u_time deltaTime = 1.0 / sampleRate;
    u_index bufSize = getBufferSize();
    u_index bufLimit = getBufferLimit();
    u_index chc = getOutputChannelCount();

    // 2. 处理通道和事件
    processChannelSnapshots();
    processInstantEvents(deltaTime, bufLimit);
    processScheduledEvents(deltaTime, bufLimit);

    // 3. 音符合成阶段
    checkNoteVoiceLimit();
    synthesizeNotes();
    waitForAllTasks();

    // 4. 音符混合阶段
    std::unordered_map<ChannelData *, std::vector<NoteTask *>> noteMixTasks;
    prepareNoteMixTasks(noteMixTasks);
    submitNoteMixTasks(noteMixTasks);
    waitForAllTasks();

    // 5. 清理和混音阶段
    cleanupFinishedNotes();

    // 清空主输出缓冲区
    for (u_index ch = 0; ch < chc; ch++) {
        memset(output[ch]._array, 0, bufLimit * sizeof(u_sample));
    }

    // 6. 混合和处理非鼓组通道
    mixNonDrumChannelsToOutput(chc, bufLimit);
    processNonDrumLimiters(chc, bufLimit);

    // 7. 混合和处理鼓组通道
    mixDrumChannelsToOutput(chc, bufLimit);
    processDrumLimiters(chc, bufLimit);
    mixDrumToMainOutput(chc, bufLimit);

    // 8. 主效果器处理
    processMasterEffects(chc, bufLimit);

    // 9. 收尾工作
    finalizeMix(bufLimit);

    processTime = (u_time_f)((u_time_f)(System::nanoTime() - t) / 1000000000.0);
}
void Mixer::waitForAllTasks() {
    if (synthMode == MODE_THREAD_POOL) {
        threadPool->waitAll();
    } else if (synthMode == MODE_FUTURE) {
        for (auto &fu : futures) {
            fu.get();
        }
        futures.clear();
    }
}
void Mixer::processChannelSnapshots() {
    std::unique_lock<std::shared_mutex> lock(channelLock);
    for (auto &data : allChannelData) {
        ChannelData &dat = *data;
        setDataSnapshotBaseInfo(dat);
        if (dat.lastSnapshotChange) {
            transferSnapshot(dat, -1);
            dat.lastSnapshotChange = false;
        }
    }
}

void Mixer::processInstantEvents(u_time deltaTime, u_index bufLimit) {
    std::unique_lock<std::shared_mutex> lock(eventLock);
    for (auto it = instantEventQueue.begin(); it != instantEventQueue.end();) {
        u_up<ChannelEvent> &event = *it;
        int64_t snapshotIndex = 0;
        auto &data = *getOrCreateMIDIChannelData(event->groupName, event->channelID);
        ChannelConfig &cfg = *data.cfgSnapshots[snapshotIndex];
        procEvent(data, cfg, *event);
        transferSnapshot(data, snapshotIndex);
        data.lastSnapshotChange = true;
        it = instantEventQueue.erase(it);
    }
}

void Mixer::processScheduledEvents(u_time deltaTime, u_index bufLimit) {
    std::unique_lock<std::shared_mutex> lock(eventLock);
    u_time now = getCurrentTime();

    for (auto it = postEventQueue.begin(); it != postEventQueue.end();) {
        auto &queue = it->second;
        // 处理该组所有到期事件
        while (!queue.empty()) {
            auto &event = queue.front();
            u_time ti = event->startAtTime - now;
            int64_t snapshotIndex = static_cast<int64_t>(ti / deltaTime);
            if (snapshotIndex < 0) snapshotIndex = 0;
            if (snapshotIndex >= static_cast<int64_t>(bufLimit)) break;

            auto &data = *getOrCreateMIDIChannelData(event->groupName, event->channelID);
            ChannelConfig &cfg = *data.cfgSnapshots[snapshotIndex];
            procEvent(data, cfg, *event);
            transferSnapshot(data, snapshotIndex);
            data.lastSnapshotChange = true;

            queue.pop_front();
        }
        // 如果该组已空，可考虑从 map 中移除
        if (queue.empty()) {
            it = postEventQueue.erase(it);
        } else {
            ++it;
        }
    }
}

void Mixer::checkNoteVoiceLimit() {
    std::vector<NoteTask *> activeNotes;
    u_index totalCount = 0;

    for (auto &data : allChannelData) {
        auto &pool = data->workingNotesPool;
        for (auto &po : pool) {
            if (!po.object) continue;
            const Note &n = po.object->note;
            if (n.forceCloseAtTime != 0) continue;  // 已在偷杀流程，不计数
            activeNotes.push_back(po.object);
            ++totalCount;
        }
    }
    if (totalCount <= voiceLimit) return;

    const u_time now = getCurrentTime();

    auto killScore = [now](const NoteTask *task) -> float {
        const Note &n = task->note;

        // 白名单：新按下的音符 0.2 秒内不参与偷杀
        // 用 startAtTime 算年龄，不依赖 preUpdateNote 是否已经跑过
        const float age = (float)(now - n.startAtTime);
        if (age < 0.2f && n.closedAtTime == 0 && n.forceCloseAtTime == 0) {
            return -1.0e9f;  // 排到最末，等同保护
        }

        float s = 0.0f;

        if (n.noMoreData) s += 1.0e7f;

        if (n.forceCloseAtTime != 0) {
            s += 1.0e5f + (float)(now - n.forceCloseAtTime) * 1.0e4f;
        } else if (n.closedAtTime != 0) {
            s += 5.0e4f + (float)(now - n.closedAtTime) * 1.0e3f;
        }

        s += age * 10.0f;

        float vel = (float)n.velocity;
        if (vel < 0.05f) vel = 0.05f;
        s += (1.0f - vel) * 500.0f;

        s += (float)n.uniqueID * 1.0e-3f;
        return s;
    };

    std::sort(activeNotes.begin(), activeNotes.end(), [&](const NoteTask *a, const NoteTask *b) { return killScore(a) > killScore(b); });

    u_index excess = totalCount - voiceLimit;
    for (u_index i = 0; i < excess; ++i) {
        NoteTask *task = activeNotes[i];
        if (!task) continue;
        Note &n = task->note;
        ChannelConfig *cfg = n.cfg;
        if (!cfg && task->data && !task->data->cfgSnapshots.empty()) {
            cfg = task->data->cfgSnapshots[0].get();
        }
        if (cfg) n.forceClose(*cfg);
        n.noMoreData = true;  // ← 无条件，立即归还
    }
}
void Mixer::synthesizeNotes() {
    std::unique_lock<std::shared_mutex> lock(channelLock);
    // 合成任务
    for (auto &data : allChannelData) {
        auto &pool = data->workingNotesPool;
        for (auto &po : pool) {
            NoteTask &task = *po.object;
            if (synthMode == MODE_THREAD_POOL) {
                threadPool->commit([this, &task]() { procNoteTask(task); });
            } else if (synthMode == MODE_FUTURE) {
                futures.push_back(std::async(std::launch::async, [this, &task]() { procNoteTask(task); }));
            } else {
                procNoteTask(task);
            }
        }
    }
}

void Mixer::prepareNoteMixTasks(std::unordered_map<ChannelData *, std::vector<NoteTask *>> &noteMixTasks) {
    std::unique_lock<std::shared_mutex> lock(channelLock);

    // 清空所有通道的输出缓冲区
    for (auto &data : allChannelData) {
        for (u_index ch = 0; ch < getOutputChannelCount(); ch++) {
            memset(data->output[ch]._array, 0, getBufferLimit() * sizeof(u_sample));
        }
    }

    // 准备混合任务
    for (auto &data : allChannelData) {
        auto &pool = data->workingNotesPool;
        for (auto &po : pool) {
            NoteTask &task = *po.object;
            ChannelData *taskData = task.data;

            auto it = noteMixTasks.find(taskData);
            if (it == noteMixTasks.end()) {
                it = noteMixTasks.emplace(taskData, std::vector<NoteTask *>()).first;
            }
            it->second.emplace_back(&task);
        }
    }
}

void Mixer::submitNoteMixTasks(std::unordered_map<ChannelData *, std::vector<NoteTask *>> &noteMixTasks) {
    std::unique_lock<std::shared_mutex> lock(channelLock);

    for (auto &data : allChannelData) {
        ChannelData &d = *data;
        std::vector<NoteTask *> *tasks = nullptr;

        auto it = noteMixTasks.find(data.get());
        if (it != noteMixTasks.end()) {
            tasks = &it->second;
        }

        if (synthMode == MODE_THREAD_POOL) {
            threadPool->commit([this, &data = *data, tasks]() { procNoteMix(data, tasks); });
        } else if (synthMode == MODE_FUTURE) {
            futures.push_back(std::async(std::launch::async, [this, &data = *data, tasks]() { procNoteMix(data, tasks); }));
        } else {
            procNoteMix(d, tasks);
        }
    }
}

void Mixer::cleanupFinishedNotes() {
    std::unique_lock<std::shared_mutex> lock(channelLock);
    // 归还对象池
    for (auto &data : allChannelData) {
        auto &pool = data->workingNotesPool;
        for (auto &po : pool) {
            NoteTask &task = *po.object;
            if (task.note.noMoreData || task.note.cfg == nullptr || task.note.cfg->noteProcessor == nullptr) {
                pool.returnObjectLater(po);
            }
        }
        pool.returnObjectLater();
    }
}

void Mixer::mixNonDrumChannelsToOutput(u_index chc, u_index bufLimit) {
    std::unique_lock<std::shared_mutex> lock(channelLock);

    for (auto &data : allChannelData) {
        if (data->getConfig().IsDrumChannel) continue;

        for (u_index ch = 0; ch < chc; ch++) {
            u_sample *mixerOut = output[ch]._array;
            u_sample *channelOut = data->output[ch]._array;

            for (u_index i = 0; i < bufLimit; i++) {
                mixerOut[i] += channelOut[i];
            }
        }
    }
}

void Mixer::processNonDrumLimiters(u_index chc, u_index bufLimit) {
    if (!useLimiter) return;

    std::unique_lock<std::shared_mutex> lock(dspLock);
    for (u_index ch = 0; ch < chc; ch++) {
        nonDrumSetLimiter[ch]->procBlock(output[ch]._array, bufLimit);
    }
}

void Mixer::mixDrumChannelsToOutput(u_index chc, u_index bufLimit) {
    // 清空鼓组输出缓冲区
    for (u_index ch = 0; ch < chc; ch++) {
        memset(drumOutput[ch]._array, 0, bufLimit * sizeof(u_sample));
    }

    std::unique_lock<std::shared_mutex> lock(channelLock);

    for (auto &data : allChannelData) {
        if (!data->getConfig().IsDrumChannel) continue;

        for (u_index ch = 0; ch < chc; ch++) {
            u_sample *chOut = data->output[ch]._array;
            u_sample *drumOut = drumOutput[ch]._array;

            for (u_index i = 0; i < bufLimit; i++) {
                drumOut[i] += chOut[i];
            }
        }
    }
}

void Mixer::processDrumLimiters(u_index chc, u_index bufLimit) {
    if (!useLimiter) return;

    std::unique_lock<std::shared_mutex> lock(dspLock);
    for (u_index ch = 0; ch < chc; ch++) {
        drumSetLimiter[ch]->procBlock(drumOutput[ch]._array, bufLimit);
    }
}

void Mixer::mixDrumToMainOutput(u_index chc, u_index bufLimit) {
    for (u_index ch = 0; ch < chc; ch++) {
        u_sample *mixerOut = output[ch]._array;
        u_sample *drumOut = drumOutput[ch]._array;

        for (u_index i = 0; i < bufLimit; i++) {
            mixerOut[i] += drumOut[i];
        }
    }
}

void Mixer::processMasterEffects(u_index chc, u_index bufLimit) {
    std::unique_lock<std::shared_mutex> lock(dspLock);

    if (useEQ) {
        for (u_index ch = 0; ch < chc; ch++) {
            spsc<DSP>(finalEQ[ch])->procBlock(output[ch]._array, bufLimit);
        }
    }

    if (useLimiter) {
        for (u_index ch = 0; ch < chc; ch++) {
            masterLimiter[ch]->procBlock(output[ch]._array, bufLimit);
        }
    }
}

void Mixer::finalizeMix(u_index bufLimit) {
    mixerCurrentSampleIndex += bufLimit;

    if (flags.hasAndRemove(FLAG_RESET)) {
        mReset();
    }
}
void Mixer::transferSnapshot(ChannelData &data, int32_t startInc) {
    auto &cfgSnapshots = data.cfgSnapshots;
    u_index bufLimit = cfgSnapshots.size();
    u_sp<ChannelConfig> last = cfgSnapshots[startInc == -1 ? bufLimit - 1 : startInc];
    for (u_index i = startInc + 1; i < bufLimit; i++) {
        ChannelConfig &curt = *cfgSnapshots[i];
        // Use set() rather than setOnlyChannelConfig() so every snapshot takes
        // shared ownership of the current NoteProcessor / instrument / tuning.
        // Otherwise snapshots only store raw pointers, which dangle as soon as
        // an earlier snapshot releases the old processor after a program change.
        curt.set(*last);
    }
}
void Mixer::reset() {
    std::unique_lock<std::shared_mutex> lock0(mixLock);
    std::unique_lock<std::shared_mutex> lock1(channelLock);
    std::unique_lock<std::shared_mutex> lock2(eventLock);
    std::unique_lock<std::shared_mutex> lock3(dspLock);
    mReset();
}
void Mixer::mReset() {
    channelData.clear();
    allChannelData.clear();
    instantEventQueue.clear();
    postEventQueue.clear();
    groupConfigMap.clear();
    mResetLimiter();
    mixerCurrentSampleIndex = 0;
    enable_MIDI_CC_EFFECT = false;
    enable_MIDI_CC_ADSR = false;
    useLimiter = true;
    auto &gCfg = getGlobalConfig();
    gCfg.tuning->setMasterTuning(440);
    gCfg.noteTransponse->val = 0;
}

u_time Mixer::getCurrentTime() const { return mixerCurrentSampleIndex / (u_time)getSampleRate(); }
u_index Mixer::getCurrentProcessingNoteCount() {
    std::unique_lock<std::shared_mutex> lock(channelLock);
    u_index sum = 0;
    for (auto &data : allChannelData) {
        sum += data->workingNotesPool.size();
    }
    return sum;
}
u_index Mixer::getPostedEventCount() {
    std::shared_lock<std::shared_mutex> lock(eventLock);
    u_index count = instantEventQueue.size();
    for (const auto &pair : postEventQueue) {
        count += pair.second.size();
    }
    return count;
}
bool Mixer::hasData() { return !postEventQueue.empty() || !instantEventQueue.empty() || getCurrentProcessingNoteCount() != 0; }

void Mixer::setDataSnapshotBaseInfo(ChannelData &data) {
    u_sample_rate sampleRate = getSampleRate();
    u_time deltaTime = 1.0 / sampleRate;
    u_index bufLimit = getBufferLimit();
    auto &cfgSnapshots = data.cfgSnapshots;
    // 填充基础信息
    for (u_index index = 0; index < bufLimit; index++) {
        ChannelConfig &current = *cfgSnapshots[index];
        current.currentTime = (mixerCurrentSampleIndex + index) * deltaTime;
        current.deltaTime = deltaTime;
        current.sampleRate = sampleRate;
    }
}
/**
 * 一对一任务
 */
void Mixer::procNoteTask(NoteTask &task) {
    u_index bufLimit = getBufferLimit();
    u_index bufSize = getBufferSize();
    Note &note = task.note;
    auto &data = *task.data;
    const auto &cfgSnapshots = data.cfgSnapshots;
    if (task.output == nullptr || task.output.length < bufSize) {
        task.output = SampleArray(bufSize);
    }
    if (procBlockMode) {
        if (task.noteSnapshots == nullptr || task.noteSnapshots.length < bufSize) {
            task.noteSnapshots = Array<Note>(bufSize);
        }
    }
    u_sample *output = task.output._array;
    // 填充Note数据
    memset(output, 0, bufLimit * sizeof(u_sample));
    if (note.uniqueID >= CHANNEL_MAX_VOICE) {
        std::cout << "Invalid Note Unique ID" << std::endl;
        flags.add(FLAG_RESET);
        return;
    }
    if (procBlockMode) {
        Note *noteSnapshots = task.noteSnapshots._array;
        for (u_index index = 0; index < bufLimit; index++) {
            ChannelConfig &cfg = *cfgSnapshots[index];
            note.cfg = &cfg;
            NoteUpdater::preUpdateNote(note, cfg);
            //
            Note &snNote = noteSnapshots[index];
            snNote.uniqueID = note.uniqueID;
            snNote.cfg = &cfg;
            snNote.set(note);
            //
            NoteUpdater::postUpdateNote(note, cfg);
        }
        auto *np = cfgSnapshots[0]->noteProcessor;
        if (np) np->getAmpBlock(noteSnapshots, output, bufLimit);
        if (np && np->noMoreData(note)) {
            note.noMoreData = true;
        }
    } else {
        for (u_index index = 0; index < bufLimit; index++) {
            ChannelConfig &cfg = *cfgSnapshots[index];
            if (note.noMoreData) break;
            note.cfg = &cfg;
            NoteUpdater::preUpdateNote(note, cfg);
            if (note.passedTime < 0) continue;
            if (cfg.noteProcessor == nullptr) {
                continue;
            }
            NoteProcessor &np = *cfg.noteProcessor;
            u_sample noteout = np.getAmp(note);
            NoteUpdater::postUpdateNote(note, cfg);
#ifdef U_DEBUG
            if (isnan(noteout) || std::abs(noteout) > 50) {
                std::cout << "Unexpected Note output value" << std::endl;
                // 调试？在此打断点重现
                np.getAmp(note);
                noteout = 0;
            }
#endif
            output[index] = noteout;
            if (np.noMoreData(note)) note.noMoreData = true;
        }
    }
}
void Mixer::procNoteMix(ChannelData &data, std::vector<NoteTask *> *noteTasks) {
    u_index bufLimit = getBufferLimit();
    auto &cfgSnapshots = data.cfgSnapshots;
    u_index chc = getOutputChannelCount();
    if (cfgSnapshots[0]->enableNotePan) {
        if (chc == 2) {
            u_sample *channelOutputL = data.output[0]._array;
            u_sample *channelOutputR = data.output[1]._array;
            memset(channelOutputL, 0, sizeof(u_sample) * bufLimit);
            memset(channelOutputR, 0, sizeof(u_sample) * bufLimit);
            if (noteTasks != nullptr) {
                for (auto &task : *noteTasks) {
                    u_sample *noteoutput = task->output._array;
                    u_index noteid = task->note.id;
                    u_index noteUid = task->note.uniqueID;
                    if (data.dsp3dnotes[noteUid] == nullptr) {
                        data.dsp3dnotes[noteUid] = mksp<Simple3DDelayer>();
                        DSP3D &dsp3d = *(spsc<DSP3D>(data.dsp3dnotes[noteUid]));
                        dsp3d.init(getSampleRate());
                        dsp3d.resetMemory();
                    }
                    DSP3D &dsp3d = *(spsc<DSP3D>(data.dsp3dnotes[noteUid]));
                    dsp3d.setPosXYZ(cfgSnapshots[0]->notePan[noteid] * 1, 0.1, 1);
                    dsp3d.setChannel(0);
                    for (u_index i = 0; i < bufLimit; i++) {
                        ChannelConfig &cfg = *cfgSnapshots[i];
                        channelOutputL[i] += dsp3d.procDsp(noteoutput[i]) * SynthUtil::getPanMultiplyL(cfg.notePan[noteid] * 0.5);
                    }
                    dsp3d.setChannel(1);
                    for (u_index i = 0; i < bufLimit; i++) {
                        ChannelConfig &cfg = *cfgSnapshots[i];
                        channelOutputR[i] += dsp3d.procDsp(noteoutput[i]) * SynthUtil::getPanMultiplyR(cfg.notePan[noteid] * 0.5);
                    }
                    /*for(u_index i=0;i < bufLimit;i++){
                            ChannelConfig & cfg=*cfgSnapshots[i];
                            channelOutputL[i]+=noteoutput[i] *
                    SynthUtil::getPanMultiplyL(cfg.notePan[noteid]);
                            channelOutputR[i]+=noteoutput[i] *
                    SynthUtil::getPanMultiplyR(cfg.notePan[noteid]);
                    }*/
                }
            }
        }
    } else {
        u_sample *allNoteOutput = data.noteOutput._array;
        memset(allNoteOutput, 0, sizeof(u_sample) * bufLimit);
        // 混合Note音符
        if (noteTasks != nullptr) {
            for (auto &task : *noteTasks) {
                u_sample *noteoutput = task->output._array;
                for (u_index i = 0; i < bufLimit; i++) {
                    ChannelConfig &cfg = *cfgSnapshots[i];
                    allNoteOutput[i] += noteoutput[i];
                }
            }
        }
        // 应用后处理
        ChannelConfig &cfg = *cfgSnapshots[0];
        NoteProcessor *noteProcessor = cfg.noteProcessor;
        if (noteProcessor) noteProcessor->postProcess(allNoteOutput, bufLimit);
        for (u_index i = 0; i < bufLimit; i++) {
            allNoteOutput[i] *= cfg.Volume;
        }

        // 应用声像
        if (auto dsp3d = data.getConfig().dsp3d) {
            for (u_index ch = 0; ch < chc; ch++) {
                dsp3d->setChannel(ch);
                dsp3d->procBlock(allNoteOutput, data.output[ch]._array, bufLimit);
            }
        } else {
            if (chc == 2) {
                u_sample *channelOutputL = data.output[0]._array;
                u_sample *channelOutputR = data.output[1]._array;
                for (u_index i = 0; i < bufLimit; i++) {
                    ChannelConfig &cfg = *cfgSnapshots[i];
                    channelOutputL[i] = allNoteOutput[i] * SynthUtil::getPanMultiplyL(cfg.Pan);
                    channelOutputR[i] = allNoteOutput[i] * SynthUtil::getPanMultiplyR(cfg.Pan);
                }
            }
        }
    }
    // 应用DSP链
    if (channelUseDSP) {
        for (u_index ch = 0; ch < chc; ch++) {
            spsc<DSP>(data.dspChain[ch])->procBlock(data.output[ch]._array, bufLimit);
        }
    }
    if (useLimiter) {
        for (u_index ch = 0; ch < chc; ch++) {
            data.limiter[ch]->procBlock(data.output[ch]._array, bufLimit);
        }
    }
}
void Mixer::sendInstantEvent(u_up<ChannelEvent> event) {
    std::unique_lock<std::shared_mutex> lock(eventLock);
    if (event->groupName.empty()) event->groupName = DEFAULT_MIDI_CHANNEL_GROUP_NAME;
    instantEventQueue.push_back(std::move(event));
}
void Mixer::postEvent(u_up<ChannelEvent> event, u_time startAt) {
    std::unique_lock<std::shared_mutex> lock(eventLock);
    if (event->groupName.empty()) {
        event->groupName = DEFAULT_MIDI_CHANNEL_GROUP_NAME;
    }
    event->startAtTime = startAt;
    auto &deq = postEventQueue[event->groupName];
    if (deq.empty() || startAt >= deq.back()->startAtTime) {
        deq.push_back(std::move(event));
        return;
    }
    // 插到第一个 startAtTime 大于 startAt 的位置之前；
    // 相同 startAtTime 的事件保持原有先后顺序。
    auto it = deq.begin();
    while (it != deq.end() && (*it)->startAtTime <= startAt) {
        ++it;
    }
    deq.insert(it, std::move(event));
}
void Mixer::postSequence(const MixerSequence &seq, u_time startDelay, u_time sequenceOffset, const String &groupName) {
    // Find the first note time without cloning the whole sequence.
    u_time firstNoteAppearTime = 0;
    bool hasNote = false;
    for (auto &entry : seq.channelEvents) {
        for (auto &eventw : entry.second) {
            if (eventw.event->getType() == EventType::NOTE_ON) {
                u_time t = eventw.event->startAtTime;
                if (!hasNote || t < firstNoteAppearTime) {
                    firstNoteAppearTime = t;
                    hasNote = true;
                }
            }
        }
    }

    u_time curTime = getCurrentTime();
    u_time postAtTime = startDelay - sequenceOffset - firstNoteAppearTime;

    struct PreStateEvent {
        ChannelEvent *event = nullptr;
        u_index index = 0;
    };
    // Events before the requested sequence offset are history. Keep only the
    // latest state per channel/control so starting mid-song does not clone and
    // replay tens of thousands of obsolete ProgramChange/CC events.
    // RPN/NRPN and Data Entry CCs are order-dependent state machines: keeping
    // only the last event per controller corrupts the selected parameter and
    // its data, so preserve their full pre-offset sequence instead.
    auto isParameterNumberControl = [](uint32_t control) {
        return control == MIDIFile::CC::RPN_MSB || control == MIDIFile::CC::RPN_LSB ||
               control == MIDIFile::CC::NRPN_MSB || control == MIDIFile::CC::NRPN_LSB ||
               control == MIDIFile::CC::DATA_ENTRY_MSB || control == MIDIFile::CC::DATA_ENTRY_LSB;
    };
    std::unordered_map<uint64_t, PreStateEvent> preStates;
    std::vector<SequenceEventWrapper> eventsv;

    for (auto &entry : seq.channelEvents) {
        auto &events = entry.second;
        u_index indexInChannel = 0;
        for (auto &eventw : events) {
            ChannelEvent &ev = *eventw.event;
            u_time shifted = ev.startAtTime + postAtTime;
            if (shifted < 0) {
                auto et = ev.getType();
                bool isNoteEvent = (et == EventType::NOTE_ON || et == EventType::NOTE_OFF ||
                                    et == EventType::NOTE_PRESSURE || et == EventType::NOTE_PITCH_BEND);
                if (!isNoteEvent) {
                    uint32_t control = 0;
                    if (et == EventType::CHANNEL_CONTROL) {
                        control = static_cast<ChannelControl &>(ev).control;
                        if (isParameterNumberControl(control)) {
                            u_up<ChannelEvent> clone = ev.clone();
                            clone->groupName = groupName;
                            eventsv.emplace_back(SequenceEventWrapper{std::move(clone), indexInChannel});
                            indexInChannel++;
                            continue;
                        }
                    }
                    uint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(ev.channelID)) << 40) |
                                   (static_cast<uint64_t>(control) << 8) |
                                   static_cast<uint64_t>(et & 0xFF);
                    preStates[key] = PreStateEvent{&ev, indexInChannel};
                }
                indexInChannel++;
                continue;
            }
            u_up<ChannelEvent> clone = ev.clone();
            clone->groupName = groupName;
            eventsv.emplace_back(SequenceEventWrapper{std::move(clone), indexInChannel});
            indexInChannel++;
        }
    }

    for (auto &entry : preStates) {
        PreStateEvent &ps = entry.second;
        if (ps.event == nullptr) continue;
        u_up<ChannelEvent> clone = ps.event->clone();
        clone->groupName = groupName;
        eventsv.emplace_back(SequenceEventWrapper{std::move(clone), ps.index});
    }

    std::sort(eventsv.begin(), eventsv.end(), compareMixerEvents);

    std::unique_lock<std::shared_mutex> lock(eventLock);
    for (auto &entry : eventsv) {
        auto &ev = entry.event;
        auto startTime = ev->startAtTime;
        if (ev->groupName.empty()) {
            ev->groupName = DEFAULT_MIDI_CHANNEL_GROUP_NAME;
        }
        ev->startAtTime = startTime + curTime + postAtTime;
        auto &deq = postEventQueue[ev->groupName];
        deq.push_back(std::move(ev));
    }
}
void Mixer::setSampleRate(u_sample_rate sr) {
    IMixer::setSampleRate(sr);
    for (u_index ch = 0; ch < getOutputChannelCount(); ch++) {
        nonDrumSetLimiter[ch]->init(sr);
        drumSetLimiter[ch]->init(sr);
        masterLimiter[ch]->init(sr);
        finalEQ[ch]->init(sr);
    }
}
void Mixer::setBufferSize(u_index bs) {
    for (u_index i = 0; i < getOutputChannelCount(); i++) {
        output[i] = SampleArray(bs);
        drumOutput[i] = SampleArray(bs);
    }
}
u_index Mixer::getBufferSize() const { return output[0].length; }
u_index Mixer::getBufferLimit() const { return bufferLimit; }
void Mixer::setBufferLimit(u_index bs) { bufferLimit = bs; }

u_sp<ChannelData> Mixer::getOrCreateMIDIChannelData(const String &groupName, s_midichannel_id channelID) {
    // 查找或创建组配置
    auto gdIt = groupConfigMap.find(groupName);
    if (gdIt == groupConfigMap.end()) {
        gdIt = groupConfigMap.emplace(groupName, mksp<ChannelConfig>()).first;
        auto &data = *gdIt->second;
        // 组配置，初始化配置为全局配置
        data.set(getGlobalConfig());
        // 隔离可变配置，避免影响全局
        data.setNoteTuning(data.tuning->newInstance());
        data.setNoteTransponse(mksp<SharedValue>(data.noteTransponse->val));
    }
    // 查找或创建通道配置
    auto outerIt = channelData.find(groupName);
    if (outerIt == channelData.end()) {
        outerIt = channelData.emplace(groupName, std::unordered_map<s_midichannel_id, u_sp<ChannelData>>()).first;
    }

    auto &innerMap = outerIt->second;
    auto innerIt = innerMap.find(channelID);
    if (innerIt == innerMap.end()) {
        // 创建新通道数据
        auto newChannelData = mksp<ChannelData>(groupName, channelID, getBufferSize());
        ChannelData &ref = *newChannelData;
        // 通道配置，先初始化配置为组配置
        ref.getConfig().set(*gdIt->second);
        ref.setSampleRate(getSampleRate());
        setDataSnapshotBaseInfo(ref);
        transferSnapshot(ref, 0);
        allChannelData.push_back(newChannelData);
        innerIt = innerMap.emplace(channelID, newChannelData).first;
        // std::cout << "NewChannel: " << groupName << ", CH: " << channelID <<
        // std::endl;
    }
    return innerIt->second;
}

void Mixer::procEvent(ChannelData &data, ChannelConfig &cfg, ChannelEvent &event) {
    switch (event.getType()) {
        case EventType::NOTE_ON: {
            procNoteOn(data, cfg, static_cast<NoteOn &>(event));
            break;
        }
        case EventType::NOTE_OFF: {
            procNoteOff(data, cfg, static_cast<NoteOff &>(event));
            break;
        }
        case EventType::NOTE_PITCH_BEND: {
            procNotePitchBend(data, cfg, static_cast<NotePitchBend &>(event));
            break;
        }
        case EventType::NOTE_PRESSURE: {
            procNotePressure(data, cfg, static_cast<NotePressure &>(event));
            break;
        }
        case EventType::CHANNEL_CONTROL: {
            procChannelControl(data, cfg, static_cast<ChannelControl &>(event));
            break;
        }
        case EventType::CHANNEL_PITCH_BEND: {
            procChannelPitchBend(data, cfg, static_cast<ChannelPitchBend &>(event));
            break;
        }
        case EventType::CHANNEL_PRESSURE: {
            procChannelPressure(data, cfg, static_cast<ChannelPressure &>(event));
            break;
        }
        case EventType::CHANNEL_PROGRAM_CHANGE: {
            procInstrument(data, cfg, static_cast<ProgramChange &>(event));
            break;
        }
        case EventType::TUNING_CHANGE: {
            procTuningChange(data, cfg, static_cast<TuningChange &>(event));
            break;
        }
        case EventType::DRUM_CHANNEL: {
            cfg.IsDrumChannel = static_cast<DrumChannel &>(event).enable;
            break;
        }
    }
}
void Mixer::procNoteOn(ChannelData &data, ChannelConfig &cfg, NoteOn &event) {
    if (Note::idInvalid(event.id)) return;
    // 等同于关闭
    if (event.velocity == static_cast<s_note_vel>(0)) {
        NoteOff off1(event.id);
        procNoteOff(data, cfg, off1);
        return;
    }
    // 没有分配音色程序，分配一个
    if (cfg.noteProcessor == nullptr) {
        NoteProcPtr ins = nullptr;
        u_sample_rate sampleRate = getSampleRate();
        auto instrp = cfg.instrument;
        if (cfg.IsDrumChannel || data.getChannelID() == 9 || event.channelID == 9) {
            ins = instrp->getDrumSet(cfg.Bank, sampleRate);
            cfg.Sustain = true;
        } else {
            ins = instrp->get(0, 0, sampleRate);
            cfg.Sustain = false;
        }
        if (ins != nullptr) {
            cfg.setNoteProcessor(ins);
            ins->init(cfg);
        }
    }
    auto &pool = data.workingNotesPool;  // 当前通道音符

    // Legato / portamento target: retarget the currently sounding note without
    // restarting its sample or envelope. This is what tracker tone portamento
    // (XM 3xx / volume column Fx) needs for an audible glide.
    if (cfg.Legato && cfg.noteProcessor != nullptr) {
        NoteTask *reuse = nullptr;
        for (auto &po : pool) {
            NoteTask &n = *po.object;
            Note &candidate = n.note;
            if (candidate.noMoreData || candidate.closedAtTime != 0 || candidate.forceCloseAtTime != 0) continue;
            if (reuse == nullptr || candidate.startAtTime >= reuse->note.startAtTime) reuse = &n;
        }
        if (reuse != nullptr) {
            Note &note = reuse->note;
            s_note_id previousId = note.id;
            cfg.noteProcessor->noteOn(cfg, event.id, event.velocity);
            note.id = event.id;
            note.lastPortamentoID = previousId;
            note.pitchBend = static_cast<float>(previousId - event.id);
            note.dataInvalidated = true;
            note.noMoreData = false;
            cfg.lastNote = &note;
            cfg.noteHoldMap[event.id] = true;
            return;
        }
    }

    // 通知音色程序
    if (cfg.noteProcessor != nullptr) cfg.noteProcessor->noteOn(cfg, event.id, event.velocity);
    // 单音模式快速关闭（软限制）
    if (cfg.MonoMode) {
        for (auto &po : pool) {
            NoteTask &n = *po.object;
            n.note.forceClose(cfg);
        }
    }
    // 相同ID快速关闭（软限制）
    for (auto &po : pool) {
        NoteTask &n = *po.object;
        if (n.note.id == event.id) {
            n.note.forceClose(cfg);
        }
    }
    // 独占类关闭逻辑（软限制）
    if (cfg.exclusiveClass[event.id] != 0) {
        uint8_t current = cfg.exclusiveClass[event.id];
        for (auto &po : pool) {
            NoteTask &n = *po.object;
            if (cfg.exclusiveClass[n.note.id] == current) {
                n.note.forceClose(cfg);
            }
        }
    }
    // 检查当前通道音符池限制（硬性限制）
    NoteTask *pnote = nullptr;
    if (pool.size() >= pool.capacity()) {
        std::cout << "NotePool is full" << std::endl;
        NoteTask *maxNote = nullptr;
        for (auto &po : pool) {
            NoteTask &n = *po.object;
            if (maxNote == nullptr || n.note.passedTime > maxNote->note.passedTime) {
                maxNote = &n;
            }
        }
        pnote = maxNote;
    } else {
        pnote = pool.borrowObject();
    }
    if (pnote == nullptr) return;
    pnote->data = &data;
    Note &note = pnote->note;
    NoteUpdater::noteOn(note, cfg, event.id, event.velocity);
}
void Mixer::procNoteOff(ChannelData &data, ChannelConfig &cfg, NoteOff &event) {
    if (Note::idInvalid(event.id)) return;
    cfg.noteHoldMap[event.id] = false;
    if (cfg.Sustain || cfg.sostenutoLock[event.id] || cfg.IsDrumChannel) {
        return;
    }
    if (cfg.noteProcessor != nullptr) cfg.noteProcessor->noteOff(cfg, event.id, event.velocity);
    auto &pool = data.workingNotesPool;
    for (auto &po : pool) {
        NoteTask &n = *po.object;
        // 可能有多个匹配
        if (n.note.id == event.id) {
            NoteUpdater::noteOff(n.note, cfg, event.velocity);
        }
    }
}
void Mixer::procNotePressure(ChannelData &data, ChannelConfig &cfg, NotePressure &event) {
    auto &pool = data.workingNotesPool;
    for (auto &po : pool) {
        NoteTask &nt = *po.object;
        Note &n = nt.note;
        if (event.id == n.id) {
            n.velocity = event.velocity;
        }
    }
}
void Mixer::procChannelPitchBend(ChannelData &data, ChannelConfig &cfg, ChannelPitchBend &event) { cfg.ChannelPitchBend = event.value; }
void Mixer::procChannelPressure(ChannelData &data, ChannelConfig &cfg, ChannelPressure &event) {
    auto &pool = data.workingNotesPool;
    for (auto &po : pool) {
        NoteTask &nt = *po.object;
        Note &n = nt.note;
        n.velocity = event.value;
    }
}
void Mixer::procNotePitchBend(ChannelData &data, ChannelConfig &cfg, NotePitchBend &event) {
    auto &pool = data.workingNotesPool;
    for (auto &po : pool) {
        NoteTask &nt = *po.object;
        Note &n = nt.note;
        if (event.id == n.id) {
            n.pitchBend = event.value;
        }
    }
}

void Mixer::procChannelControl(ChannelData &data, ChannelConfig &cfg, ChannelControl &cc) {
    if (!data.ENABLE_MIDI_CHANNEL_CONTROL) return;
    switch (cc.control) {
        case MIDIFile::CC::VOLUME:
            cfg.Volume = std::pow(cc.value / 127.0f, 2.0f);
            break;
        case MIDIFile::CC::EXPRESSION:
            cfg.Expression = std::pow(cc.value / 127.0f, 2.0f);
            break;
        case MIDIFile::CC::BREATH:
            cfg.Breath = std::pow(cc.value / 127.0f, 2.0f);
            break;
        case MIDIFile::CC::FOOT:
            cfg.Foot = std::pow(cc.value / 127.0f, 2.0f);
            break;
        case MIDIFile::CC::PAN:
            if (auto dsp3d = data.getConfig().dsp3d) {
                dsp3d->setPos((cc.value - 64.0f) / 127.0f, 0, 3);
            } else {
                if (cc.value == 64)
                    cfg.Pan = 0;
                else if (cc.value < 64)
                    cfg.Pan = (cc.value - 64.0f) / 64.0f;
                else
                    cfg.Pan = (cc.value - 64.0f) / 63.0f;
            }
            break;
        case MIDIFile::CC::SUSTAIN_SWITCH:
            if (cfg.IsDrumChannel) {
                cfg.Sustain = true;
                return;
            }
            cfg.Sustain = cc.value >= 64;
            closeNotSustainNotes(data, cfg);
            break;
        case MIDIFile::CC::RESET_ALL_CONTROLLERS:
            if (auto dsp3d = data.getConfig().dsp3d) {
                dsp3d->setPos(0, 0, 3);
            }
            cfg.reset();
            if (cc.channelID == 9) {
                cfg.IsDrumChannel = true;
            }
            break;
        case MIDIFile::CC::RESET_MUTE_ALL_NOTES: {
            auto &pool = data.workingNotesPool;
            pool.returnAllObject();
            mResetLimiter();
        } break;
        case MIDIFile::CC::ALL_NOTES_OFF: {
            cfg.allNotesOff();
            bool offMap[CHANNEL_MAX_NOTE_ID]{false};
            auto &pool = data.workingNotesPool;
            for (auto &po : pool) {
                NoteTask &n = *po.object;
                n.note.requestClose(cfg);
                offMap[n.note.id] = true;
            }
            if (cfg.noteProcessor != nullptr) {
                for (u_index i = 0; i < CHANNEL_MAX_NOTE_ID; i++) {
                    if (offMap[i]) cfg.noteProcessor->noteOff(cfg, i, 0);
                }
            }
        } break;
        case MIDIFile::CC::EFFECT_REVERB:
            if (enable_MIDI_CC_EFFECT) data.setReverb(cc.value / 127.0f);
            break;
        case MIDIFile::CC::EFFECT_CHORUS:
            if (enable_MIDI_CC_EFFECT) data.setChorus(cc.value / 127.0f);
            break;
        case MIDIFile::CC::EFFECT_DETUNE:
            if (enable_MIDI_CC_EFFECT) data.setDetune(cc.value / 127.0f);
            break;
        case MIDIFile::CC::EFFECT_PHASER:
            if (enable_MIDI_CC_EFFECT) data.setPhaser(cc.value / 127.0f);
            break;
        case MIDIFile::CC::RPN_MSB:
            cfg.nrpn.reset();
            cfg.rpn.reset();
            cfg.rpn.selectMSB(cc.value & 0x7f);
            break;
        case MIDIFile::CC::RPN_LSB:
            cfg.rpn.selectLSB(cc.value & 0x7f);
            break;
        case MIDIFile::CC::NRPN_MSB:
            cfg.rpn.reset();
            cfg.nrpn.reset();
            cfg.nrpn.selectMSB(cc.value & 0x7f);
            break;
        case MIDIFile::CC::NRPN_LSB:
            cfg.rpn.reset();
            cfg.nrpn.selectLSB(cc.value & 0x7f);
            break;
        case MIDIFile::CC::DATA_ENTRY_MSB:  // msb先来
            cfg.rpn.setDataMSB(cc.value & 0x7f);
            cfg.nrpn.setDataMSB(cc.value & 0x7f);
            procDataEntry(false, data, cfg, cc);
            break;
        case MIDIFile::CC::DATA_ENTRY_LSB:
            cfg.rpn.setDataLSB(cc.value & 0x7f);
            cfg.nrpn.setDataLSB(cc.value & 0x7f);
            procDataEntry(true, data, cfg, cc);
            break;
        case MIDIFile::CC::BANK:
            cfg.Bank = (cc.value & 0x7f) << 7;
            break;
        case MIDIFile::CC::BANK + 32:
            cfg.Bank |= (cc.value & 0x7f);
            break;
        case MIDIFile::CC::MONO_MODE:
            cfg.MonoMode = true;
            break;
        case MIDIFile::CC::POLY_MODE:
            cfg.MonoMode = false;
            break;
        case MIDIFile::CC::MODULATION:
            cfg.Modulation = (cc.value / 127.0f);
            break;
        case MIDIFile::CC::PORTAMENTO_TIME:
            cfg.PortamentoTime = (std::pow(10.0f, cc.value / 127.0f) - 1.0f) / 9.0f;
            break;
        case MIDIFile::CC::PORTAMENTO_SWITCH:
            cfg.Portamento = (cc.value >= 64);
            break;
        case MIDIFile::CC::LEGATO_EFFECT_SWITCH:
            cfg.Legato = (cc.value >= 64);
            break;
        case MIDIFile::CC::SOSTENUTO_SWITCH:
            cfg.Sostenuto = (cc.value >= 64);
            cfg.sostenutoChange();
            closeNotSustainNotes(data, cfg);
            break;
        case MIDIFile::CC::SOFT_PEDAL_SWITCH:
            cfg.SoftPedal = (cc.value >= 64);
            break;
        case MIDIFile::CC::VIBRATO_RATE:
            cfg.ModRate = std::pow(10.0f, cc.value / 127.0f) - 1.0f;
            break;
        case MIDIFile::CC::VIBRATO_DEPTH:
            cfg.ModDepth = (cc.value / 127.0f);
            break;
        case MIDIFile::CC::VIBRATO_DELAY:
            cfg.ModDelay = (std::pow(10.0f, cc.value / 127.0f) - 1.0f) / 9.0f;
            break;
        case MIDIFile::CC::ATTACK_TIME:
            /*if(enable_MIDI_CC_ADSR){
                    u_sp<AHDSREnvelop> a=getAHDSREnv();
                    if(a){
                            a->attackTime=pow(10000.0, cc.value / 127.0f) /
            1000.0;
                    }
            }*/
            break;
        case MIDIFile::CC::DECAY_TIME:
            /*if(enable_MIDI_CC_ADSR){
                    u_sp<AHDSREnvelop> a=getAHDSREnv();
                    if(a){
                            a->decayTime=pow(10000.0, cc.value / 127.0f) /
            1000.0;
                    }
            }*/
            break;
        case MIDIFile::CC::RELEASE_TIME:
            /*if(enable_MIDI_CC_ADSR){
                    u_sp<AHDSREnvelop> a=getAHDSREnv();
                    if(a){
                            a->releaseTime=pow(10000.0, cc.value / 127.0f) /
            1000.0;
                    }
            }*/
            break;
        default:
            // std::cout << "Unimplemented Control: " << (int)cc.control << "="
            // << (int)cc.value << std::endl;
            break;
    }
    if (cfg.noteProcessor != nullptr) cfg.noteProcessor->cc(cfg, cc);
}
void Mixer::procDataEntry(bool lsb, ChannelData &data, ChannelConfig &cfg, ChannelControl &cc) {
    PNData &rpn = cfg.rpn;
    if (rpn.active) {
        switch (rpn.select) {
            case 0:  // setPitchBendRange
                cfg.PitchBendRange = ((float)(rpn.dataMSB + rpn.dataLSB / 100.0));
                break;
            case 1:  // FineTune
                cfg.FineTune = (float)((rpn.data - 8192.0) / 8192.0);
                break;
            case 2:  // CoarseTune
                cfg.CoarseTune = rpn.dataMSB - 64;
                break;
                // default:
                //	System.out.println("Unimplemented RPN:"+rpnController+"
                //= "+pnDataValue); 	break;
        }
    } else if (cfg.nrpn.active) {
        procNRPN(lsb, data, cfg, cc);
    }
}
void Mixer::procNRPN(bool lsb, ChannelData &data, ChannelConfig &cfg, ChannelControl &cc) {
    auto &nrpn = cfg.nrpn;
    uint16_t nrpnController = nrpn.select;
    uint16_t value = nrpn.data;
    switch (nrpnController) {
        case NRPN::MIXER_LIMITER:
            setUseLimiter(value >= 64);
            break;
        case NRPN::MIXER_ENABLE_MIDI_CC_EFFECT:
            enable_MIDI_CC_EFFECT = value >= 64;
            break;
        case NRPN::MIXER_ENABLE_MIDI_CC_ADSR:
            enable_MIDI_CC_ADSR = value >= 64;
            break;
        case NRPN::CHANNEL_3D_YAW:
            if (lsb)
                if (auto dsp3d = data.getConfig().dsp3d) dsp3d->setPos(value * 2.0 / PNData::LSB_MAX - 1.0, dsp3d->pitch, dsp3d->distance);
            break;
        case NRPN::CHANNEL_3D_PITCH:
            if (lsb)
                if (auto dsp3d = data.getConfig().dsp3d) dsp3d->setPos(dsp3d->yaw, value * 2.0 / PNData::LSB_MAX - 1.0, dsp3d->distance);
            break;
        case NRPN::CHANNEL_3D_DISTANCE:
            if (lsb)
                if (auto dsp3d = data.getConfig().dsp3d) dsp3d->setPos(dsp3d->yaw, dsp3d->pitch, value * 100 / PNData::LSB_MAX);
            break;
        case NRPN::CHANNEL_3D_X:
            if (lsb)
                if (auto dsp3d = data.getConfig().dsp3d) dsp3d->setPosXYZ(value * 1000 / PNData::LSB_MAX - 500.0, dsp3d->y, dsp3d->z);
            break;
        case NRPN::CHANNEL_3D_Y:
            if (lsb)
                if (auto dsp3d = data.getConfig().dsp3d) dsp3d->setPosXYZ(dsp3d->x, value * 1000 / PNData::LSB_MAX - 500.0, dsp3d->z);
            break;
        case NRPN::CHANNEL_3D_Z:
            if (lsb)
                if (auto dsp3d = data.getConfig().dsp3d) dsp3d->setPosXYZ(dsp3d->x, dsp3d->y, value * 1000 / PNData::LSB_MAX - 500.0);
            break;
        case NRPN::GROUP_TUNING_BY_A:
            if (lsb) {
                float freq = Util::clamp((float)value / 10.0f, 20.0f, 1600.0f);
                auto gdIt = groupConfigMap.find(cc.groupName);
                if (gdIt != groupConfigMap.end()) {
                    gdIt->second->tuning->setMasterTuning(freq);
                }
            }
            break;
        case NRPN::GROUP_TRANSPONSE:
            if (!lsb) {
                auto gdIt = groupConfigMap.find(cc.groupName);
                if (gdIt != groupConfigMap.end()) {
                    gdIt->second->noteTransponse->val = nrpn.dataMSB - 24;
                }
            }
            break;
        default:
            // System::out->println(String("Unimplemented NRPN:")+nrpnController+" = "+value);
            break;
    }
}
std::vector<u_sp<IChannel>> Mixer::getAllChannels() const {
    std::vector<u_sp<IChannel>> chann;
    for (auto &i : allChannelData) {
        chann.emplace_back(spsc<IChannel>(i));
    }
    return chann;
}
void Mixer::resetLimiter() {
    std::unique_lock<std::shared_mutex> lock(dspLock);
    mResetLimiter();
}
void Mixer::mResetLimiter() {
    for (u_index i = 0; i < getOutputChannelCount(); i++) {
        masterLimiter[i]->resetMemory();
        nonDrumSetLimiter[i]->resetMemory();
        drumSetLimiter[i]->resetMemory();
    }
}

void Mixer::procTuningChange(ChannelData &data, ChannelConfig &cfg, TuningChange &event) { data.getConfig().setNoteTuning(event.value); }
void Mixer::procInstrument(ChannelData &data, ChannelConfig &cfg, ProgramChange &event) {
    if (!data.ENABLE_MIDI_PROGRAM_CHANGE) return;
    NoteProcPtr ptr = nullptr;
    auto instr = data.getConfig().instrument;
    u_sample_rate sampleRate = getSampleRate();
    if (event.noteProcessor != nullptr) {
        ptr = event.noteProcessor;
        cfg.Program = -2;
    } else if (instr == nullptr) {
        std::cout << "InstrumentProvider not set" << std::endl;
        ptr = SynthUtil::getDefault();
    } else if (cfg.IsDrumChannel || event.channelID == 9 || data.getChannelID() == 9) {
        if (cfg.Program == 128) return;
        ptr = instr->getDrumSet(cfg.Bank, sampleRate);
        cfg.Sustain = true;
        cfg.Program = 128;
    } else {
        if (cfg.Program == event.id) return;
        ptr = instr->get(cfg.Bank, event.id, sampleRate);
        cfg.Program = event.id;
        if (ptr == nullptr) {
            std::cout << "ProgramChange[Not found]: " << std::to_string(event.id) << ", CH:" << event.channelID << std::endl;
            ptr = SynthUtil::getDefault();
        }
    }
    if (ptr != nullptr) {
        auto &pool = data.workingNotesPool;
        for (auto &po : pool) {
            NoteTask &n = *po.object;
            Note &note = n.note;
            note.forceClose(cfg);
            std::cout << "Closed note: " << std::to_string(note.id) << std::endl;
        }
        ptr->init(cfg);
        cfg.setNoteProcessor(ptr);
    }
    // std::cout << "ProgramChange: " << data.groupName << ", CH:" <<
    // (int)data.channelID << ", P:" << event.id << std::endl;
}
void Mixer::closeNotSustainNotes(ChannelData &data, ChannelConfig &cfg) {
    // 关闭未被延音保持的音符
    if (cfg.Sustain) return;
    bool offMap[CHANNEL_MAX_NOTE_ID]{false};
    auto &pool = data.workingNotesPool;
    for (auto &po : pool) {
        NoteTask &n = *po.object;
        Note &note = n.note;
        if (cfg.sostenutoLock[note.id]) continue;
        if (!cfg.noteHoldMap[note.id]) {
            offMap[note.id] = true;
            note.requestClose(cfg);
        }
    }
    if (cfg.noteProcessor != nullptr) {
        for (u_index i = 0; i < CHANNEL_MAX_NOTE_ID; i++) {
            if (offMap[i]) cfg.noteProcessor->noteOff(cfg, i, 0);
        }
    }
}
void Mixer::setSynthMode(int8_t mode, int32_t cores) {
    synthMode = mode;
    if (cores == -1) cores = Runtime::getRuntime().availableProcessors();
    if (mode == MODE_THREAD_POOL) {
        delete threadPool;
        threadPool = new FixedThreadPool(cores);
    }
}
u_sp<DSPChain> *Mixer::getEQ() { return finalEQ; }
u_sp<IChannel> Mixer::getMIDIChannel(const String &group, s_midichannel_id ch) {
    std::unique_lock<std::shared_mutex> lock(channelLock);
    return getOrCreateMIDIChannelData(group, ch);
}
u_sample *Mixer::getOutput(uint32_t chIndex) const { return output[chIndex]._array; }
s_sample_index Mixer::getCurrentSampleIndex() const { return mixerCurrentSampleIndex; }
bool Mixer::hasMIDIChannel(const String &groupName, s_midichannel_id channelID) {
    auto outerIt = channelData.find(groupName);
    if (outerIt == channelData.end()) return false;
    auto &innerMap = outerIt->second;
    auto innerIt = innerMap.find(channelID);
    if (innerIt == innerMap.end()) return false;
    return true;
}
