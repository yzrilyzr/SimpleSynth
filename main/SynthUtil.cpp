#include "SynthUtil.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <unordered_map>

#include "Mixer.h"
#include "array/Array.hpp"
#include "dsp/IIR.h"
#include "dsp/IIRUtil.h"
#include "instrument/SimpleWaveTable.h"
#include "instrument/XMInstrument.h"
#include "interface/NoteProcessor.h"
#include "synth/physic/KarplusStrongSrc.h"
#include "synth/util/AmpBuilder.h"
#include "synth/util/EnvUtil.h"
#include "util/MO3File.h"
#include "util/Random.h"

using namespace yzrilyzr_util;
using namespace yzrilyzr_array;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_io;
using namespace yzrilyzr_collection;
using namespace yzrilyzr_lang;

using namespace yzrilyzr_simplesynth;
namespace {
// The Mixer reserves MIDI channel 9 for GM drum sets (getDrumSet). Tracker
// modules use their channel index directly and channel 9 is a normal melodic
// channel in XM/MO3, so skip channel 9 when mapping tracker channels.
static s_midichannel_id trackerChannelToMixerChannel(u_index trackerChannel) {
    return static_cast<s_midichannel_id>(trackerChannel < 9 ? trackerChannel : trackerChannel + 1);
}
}  // namespace
String TickChange::toString() const { return StringFormat::format("[TickChange:%.2fms Start:%d]", tick * 1000.0f, startAtTick); }
u_sample SynthUtil::getPanMultiplyL(float pan) {
    if (!std::isfinite(pan)) pan = 0;
    pan = std::clamp(pan, -1.0f, 1.0f);
    return static_cast<u_sample>(Math::sqrt((1.0f - pan) * 0.5f));
}
u_sample SynthUtil::getPanMultiplyR(float pan) {
    if (!std::isfinite(pan)) pan = 0;
    pan = std::clamp(pan, -1.0f, 1.0f);
    return static_cast<u_sample>(Math::sqrt((1.0f + pan) * 0.5f));
}
void SynthUtil::sequenceToMIDI(u_sp<MixerSequence> mixerSeq, OutputStream &os) {
    if (mixerSeq == nullptr) return;
    auto midiSeq = mksp<MIDIFile::MIDISequence>();
    midiSeq->midiFormat = 1;             // 多音轨格式
    midiSeq->ticksForQuarterNote = 480;  // 标准PPQ
    const double bpm = 120;
    const double ticksPerSecond = midiSeq->ticksForQuarterNote * bpm / 60.0;

    auto tempoTrack = mksp<MIDIFile::Track>();
    u_sp<MIDIFile::FFMessage> tickEvent = mksp<MIDIFile::FFMessage>(0);
    tickEvent->type = 0x51;
    int32_t microsecondsPerQuarter = static_cast<int32_t>(60.0 * 1000000.0 / bpm);
    tickEvent->quarterNoteDurationMicroSeconds = microsecondsPerQuarter;
    tickEvent->b = UByteArray(3);
    tickEvent->b[0] = (microsecondsPerQuarter >> 16) & 0xff;
    tickEvent->b[1] = (microsecondsPerQuarter >> 8) & 0xff;
    tickEvent->b[2] = microsecondsPerQuarter & 0xff;
    tempoTrack->events.add(tickEvent);
    midiSeq->tracks.add(tempoTrack);

    auto clamp7bit = [](int32_t v) -> int32_t {
        return std::max<int32_t>(0, std::min<int32_t>(127, v));
    };
    auto velocityTo7bit = [&](float v) -> int32_t {
        if (!std::isfinite(v)) return 0;
        return clamp7bit(static_cast<int32_t>(std::lround(v * 127.0f)));
    };

    auto eventTimeOf = [](const ChannelEvent &ev) -> u_time {
        u_time t = ev.startAtTime;
        return std::isfinite(t) ? t : 0;
    };
    auto eventTickOf = [&](const ChannelEvent &ev) -> int64_t {
        u_time t = eventTimeOf(ev);
        if (t < 0) t = 0;
        return static_cast<int64_t>(std::llround(static_cast<double>(t) * ticksPerSecond));
    };

    struct ProgramEvent {
        const SequenceEventWrapper *wrapper;
        s_midichannel_id sourceChannel;
    };
    struct ProgramGroup {
        int32_t program = 0;
        int64_t startTick = 0;
        bool hasStartTick = false;
        bool hasAnyEvent = false;
        std::vector<ProgramEvent> events;
    };
    std::map<int32_t, ProgramGroup> programGroups;
    std::unordered_map<s_midichannel_id, std::vector<const SequenceEventWrapper *>> orderedByChannel;

    auto getGroup = [&](int32_t program) -> ProgramGroup & {
        auto it = programGroups.find(program);
        if (it == programGroups.end()) {
            ProgramGroup group;
            group.program = program;
            it = programGroups.emplace(program, std::move(group)).first;
        }
        return it->second;
    };
    auto updateStartTick = [&](ProgramGroup &group, int64_t tick) {
        if (!group.hasStartTick || tick < group.startTick) {
            group.startTick = tick;
            group.hasStartTick = true;
        }
    };

    // Gather every source channel's events and merge them globally by the
    // active ProgramChange value. The same program always ends up in one track.
    for (const auto &channelEntry : mixerSeq->channelEvents) {
        s_midichannel_id globalChannel = channelEntry.first;
        auto &events = channelEntry.second;
        if (events.empty()) continue;

        std::vector<const SequenceEventWrapper *> ordered;
        ordered.reserve(events.size());
        for (const auto &wrapper : events) ordered.push_back(&wrapper);
        std::stable_sort(ordered.begin(), ordered.end(), [&](const SequenceEventWrapper *a, const SequenceEventWrapper *b) {
            u_time ta = eventTimeOf(*a->event);
            u_time tb = eventTimeOf(*b->event);
            if (ta != tb) return ta < tb;
            return a->index < b->index;
        });
        orderedByChannel[globalChannel] = ordered;

        std::vector<int32_t> programValues;
        for (const SequenceEventWrapper *wrapper : ordered) {
            if (wrapper->event->getType() == EventType::CHANNEL_PROGRAM_CHANGE) {
                auto *progChange = static_cast<ProgramChange *>(wrapper->event.get());
                programValues.push_back(clamp7bit(progChange->id));
            }
        }

        // Only split a channel by program when it has at least two program
        // changes and at least one of them differs from the first one.
        bool splitByProgram = false;
        if (programValues.size() >= 2) {
            for (int32_t value : programValues) {
                if (value != programValues[0]) {
                    splitByProgram = true;
                    break;
                }
            }
        }

        int32_t currentProgram = programValues.empty() ? 0 : programValues[0];
        for (const SequenceEventWrapper *wrapper : ordered) {
            ChannelEvent &event = *wrapper->event;
            if (dynamic_cast<TickChange *>(&event) != nullptr) continue;
            int64_t tick = eventTickOf(event);
            if (tick < 0) tick = 0;
            if (event.getType() == EventType::CHANNEL_PROGRAM_CHANGE) {
                if (splitByProgram) {
                    auto *progChange = static_cast<ProgramChange *>(&event);
                    currentProgram = clamp7bit(progChange->id);
                }
                ProgramGroup &group = getGroup(currentProgram);
                updateStartTick(group, tick);
                group.hasAnyEvent = true;
                continue;
            }
            ProgramGroup &group = getGroup(currentProgram);
            group.events.push_back(ProgramEvent{wrapper, globalChannel});
            updateStartTick(group, tick);
            group.hasAnyEvent = true;
        }
    }

    auto buildTrack = [&](const ProgramGroup &group, int trackPort, int targetStatusChannel) -> u_sp<MIDIFile::Track> {
        auto track = mksp<MIDIFile::Track>();
        if (trackPort > 0) {
            auto portMeta = mksp<MIDIFile::FFMessage>(0);
            portMeta->type = 0x21;
            portMeta->b = UByteArray(1);
            portMeta->b[0] = static_cast<uint8_t>(std::min(trackPort, 127));
            track->events.add(portMeta);
        }
        const u_index baseEventCount = track->events.size();

        int64_t startTick = group.startTick;
        if (startTick < 0) startTick = 0;
        // Each program track emits exactly one ProgramChange at its start.
        track->events.add(mksp<MIDIFile::MIDIProgramChange>(
            static_cast<int32_t>(std::min<int64_t>(startTick, Integer_MAX_VALUE)),
            0xC0 | targetStatusChannel, clamp7bit(group.program)));
        int64_t lastTick = startTick;

        struct SourceState {
            bool activeNote[128] = {};
            int activeCount = 0;
            bool monoMode = false;
            bool monoInitialized = false;
        };
        std::unordered_map<s_midichannel_id, SourceState> states;

        auto getState = [&](s_midichannel_id sourceChannel, int64_t atTick) -> SourceState & {
            SourceState &state = states[sourceChannel];
            if (!state.monoInitialized) {
                state.monoInitialized = true;
                bool mono = false;
                auto it = orderedByChannel.find(sourceChannel);
                if (it != orderedByChannel.end()) {
                    for (const SequenceEventWrapper *wrapper : it->second) {
                        ChannelEvent &ev = *wrapper->event;
                        if (dynamic_cast<TickChange *>(&ev) != nullptr) continue;
                        int64_t tick = eventTickOf(ev);
                        if (tick < 0) tick = 0;
                        if (tick > atTick) break;
                        if (ev.getType() == EventType::CHANNEL_CONTROL) {
                            auto *cc = static_cast<ChannelControl *>(&ev);
                            if (cc->control == MIDIFile::CC::MONO_MODE)
                                mono = true;
                            else if (cc->control == MIDIFile::CC::POLY_MODE)
                                mono = false;
                        }
                    }
                }
                state.monoMode = mono;
            }
            return state;
        };

        for (const ProgramEvent &item : group.events) {
            ChannelEvent &event = *item.wrapper->event;
            if (dynamic_cast<TickChange *>(&event) != nullptr) continue;
            auto eventType = event.getType();
            // The active ProgramChange was emitted once at track start.
            if (eventType == EventType::CHANNEL_PROGRAM_CHANGE) continue;
            int64_t tick = eventTickOf(event);
            if (tick < lastTick) tick = lastTick;
            int32_t baseDelta = static_cast<int32_t>(std::min<int64_t>(tick - lastTick, Integer_MAX_VALUE));
            bool deltaUsed = false;
            auto takeDelta = [&]() -> int32_t {
                if (!deltaUsed) {
                    deltaUsed = true;
                    lastTick = tick;
                    return baseDelta;
                }
                return 0;
            };
            SourceState &state = getState(item.sourceChannel, tick);
            auto emitNoteOff = [&](SourceState &st, int id, int vel) {
                if (id < 0 || id > 127 || !st.activeNote[id]) return;
                st.activeNote[id] = false;
                st.activeCount--;
                track->events.add(mksp<MIDIFile::MIDINote>(takeDelta(), 0x80 | targetStatusChannel, id, clamp7bit(vel)));
            };
            auto closeAllNotes = [&](SourceState &st) {
                for (int n = 0; n < 128; n++) {
                    if (st.activeNote[n]) emitNoteOff(st, n, 0);
                }
            };

            if (eventType == EventType::NOTE_ON) {
                auto *noteOn = static_cast<NoteOn *>(&event);
                int id = noteOn->id;
                int vel = velocityTo7bit(noteOn->velocity);
                if (id < 0 || id > 127) continue;
                if (vel <= 0) {
                    emitNoteOff(state, id, 0);
                    continue;
                }
                if (state.monoMode && state.activeCount > 0) closeAllNotes(state);
                if (state.activeNote[id]) emitNoteOff(state, id, 0);
                track->events.add(mksp<MIDIFile::MIDINote>(takeDelta(), 0x90 | targetStatusChannel, id, vel));
                state.activeNote[id] = true;
                state.activeCount++;
            } else if (eventType == EventType::NOTE_OFF) {
                auto *noteOff = static_cast<NoteOff *>(&event);
                int id = noteOff->id;
                if (id < 0 || id > 127) continue;
                int vel = velocityTo7bit(noteOff->velocity);
                emitNoteOff(state, id, vel);
            } else if (eventType == EventType::NOTE_PRESSURE) {
                auto *notePressure = static_cast<NotePressure *>(&event);
                int id = notePressure->id;
                int vel = velocityTo7bit(notePressure->velocity);
                if (id < 0 || id > 127) continue;
                track->events.add(mksp<MIDIFile::MIDINote>(takeDelta(), 0xA0 | targetStatusChannel, id, vel));
            } else if (eventType == EventType::CHANNEL_PITCH_BEND) {
                auto *pitchBend = static_cast<ChannelPitchBend *>(&event);
                float value = std::isfinite(pitchBend->value) ? pitchBend->value : 0.0f;
                value = std::clamp(value, -1.0f, 1.0f);
                int midiValue = static_cast<int>(std::lround((value + 1.0f) * 8192.0f));
                midiValue = std::max(0, std::min(16383, midiValue));
                uint8_t lsb = static_cast<uint8_t>(midiValue & 0x7F);
                uint8_t msb = static_cast<uint8_t>((midiValue >> 7) & 0x7F);
                track->events.add(mksp<MIDIFile::MIDIPitchBend>(takeDelta(), 0xE0 | targetStatusChannel, lsb, msb));
            } else if (eventType == EventType::CHANNEL_PRESSURE) {
                auto *channelPressure = static_cast<ChannelPressure *>(&event);
                int value = velocityTo7bit(channelPressure->value);
                track->events.add(mksp<MIDIFile::MIDIChannelPressure>(takeDelta(), 0xD0 | targetStatusChannel, value));
            } else if (eventType == EventType::CHANNEL_CONTROL) {
                auto *channelControl = static_cast<ChannelControl *>(&event);
                // Internal XM/MO3 effect state uses control 256, which is not a valid MIDI CC.
                if (channelControl->control < 0 || channelControl->control > 127) continue;
                int control = channelControl->control;
                int value = clamp7bit(channelControl->value);
                if (control == MIDIFile::CC::ALL_NOTES_OFF || control == MIDIFile::CC::RESET_MUTE_ALL_NOTES) {
                    closeAllNotes(state);
                    continue;
                }
                if (control == MIDIFile::CC::MONO_MODE) {
                    state.monoMode = true;
                    continue;
                }
                if (control == MIDIFile::CC::POLY_MODE) {
                    state.monoMode = false;
                    continue;
                }
                track->events.add(mksp<MIDIFile::MIDIChannelControl>(takeDelta(), 0xB0 | targetStatusChannel, control, value));
            }
        }

        // Close all remaining notes at the end of this track.
        for (auto &entry : states) {
            SourceState &st = entry.second;
            for (int n = 0; n < 128; n++) {
                if (st.activeNote[n]) {
                    st.activeNote[n] = false;
                    track->events.add(mksp<MIDIFile::MIDINote>(0, 0x80 | targetStatusChannel, n, 0));
                }
            }
            st.activeCount = 0;
        }
        if (track->events.size() > baseEventCount) return track;
        return nullptr;
    };

    int trackOrdinal = 0;
    for (auto &entry : programGroups) {
        ProgramGroup &group = entry.second;
        if (!group.hasAnyEvent) continue;
        std::stable_sort(group.events.begin(), group.events.end(), [&](const ProgramEvent &a, const ProgramEvent &b) {
            u_time ta = eventTimeOf(*a.wrapper->event);
            u_time tb = eventTimeOf(*b.wrapper->event);
            if (ta != tb) return ta < tb;
            return a.wrapper->index < b.wrapper->index;
        });
        int trackPort = trackOrdinal / 16;
        int targetChannel = trackOrdinal % 16;
        auto track = buildTrack(group, trackPort, targetChannel);
        if (track != nullptr) {
            midiSeq->tracks.add(track);
            trackOrdinal++;
        }
    }

    midiSeq->midiTrackCount = midiSeq->tracks.size();
    // toStream() automatically appends the 0xFF 0x2F End Of Track meta event.
    if (midiSeq->midiTrackCount > 0) {
        midiSeq->toStream(os);
    }
}
u_sp<MixerSequence> SynthUtil::parseMIDI(InputStream &is) {
    try {
        u_sp<MixerSequence> mixerSequence = mksp<MixerSequence>();
        auto midiSequence = MIDIFile::parse(is);
        if (midiSequence == nullptr) return nullptr;
        int noteShift = 0;
        std::vector<u_up<ChannelEvent>> ticks;
        bool isGS = midiSequence->standard == MIDIFile::Standard::ROLAND_GENERAL_STANDARD;
        bool isXG = midiSequence->standard == MIDIFile::Standard::YAMAHA_EXTENDED_GENERAL;
        if (isGS) System::out->println("MIDI GS");
        if (isXG) System::out->println("MIDI XG");
        // 设置gm鼓组通道
        mixerSequence->postToSequence(9, mkup<DrumChannel>(true), 0);
        mixerSequence->postToSequence(9, mkup<ProgramChange>(16), 0);

        for (u_index ii = 0; ii < midiSequence->tracks.size(); ii++) {
            int midiPort = 0;
            auto t = midiSequence->tracks.get(ii);
            double delay = 0;
            int delayTicks = 0;
            float ticksSecond = 0.001f;
            for (u_index jj = 0; jj < t->events.size(); jj++) {
                auto e = t->events.get(jj);
                if (e == nullptr) continue;
                delayTicks += e->deltaTimeTicks;
                delay += e->deltaTimeTicks * ticksSecond;
                for (int32_t i = (int32_t)ticks.size() - 1; i >= 0; i--) {
                    u_up<ChannelEvent> &m = ticks[i];
                    TickChange *change = (TickChange *)m.get();
                    if (delayTicks >= change->startAtTick) {
                        // if(change->tick!=ticksSecond){
                        ticksSecond = change->tick;
                        delay = m->startAtTime + (delayTicks - change->startAtTick) * ticksSecond;
                        //}
                        break;
                    }
                }
                MIDIFile::EventType et = e->getType();
                if (et == MIDIFile::EventType::Note) {
                    auto mnote = spsc<MIDIFile::MIDINote>(e);
                    int channel = mnote->channel;
                    channel += midiPort * 16;
                    if (mnote->action == 0) {
                        u_up<ChannelEvent> n1 = mkup<NoteOff>(mnote->id + noteShift, mnote->velocity / 127.0f);
                        mixerSequence->postToSequence(channel, std::move(n1), delay);
                    } else if (mnote->action == 1) {
                        u_up<ChannelEvent> n1 = mkup<NoteOn>(mnote->id + noteShift, mnote->velocity / 127.0f);
                        mixerSequence->postToSequence(channel, std::move(n1), delay);
                    } else if (mnote->action == 2) {
                        u_up<ChannelEvent> n1 = mkup<NotePressure>(mnote->id + noteShift, mnote->velocity / 127.0f);
                        mixerSequence->postToSequence(channel, std::move(n1), delay);
                    }
                } else if (et == MIDIFile::EventType::ChannelPitchBend) {
                    auto pitchBend = spsc<MIDIFile::MIDIPitchBend>(e);
                    int channel = pitchBend->channel;
                    channel += midiPort * 16;
                    u_up<ChannelEvent> n1 = mkup<ChannelPitchBend>((pitchBend->value - 8192.0f) / 8192.0f);
                    mixerSequence->postToSequence(channel, std::move(n1), delay);
                } else if (et == MIDIFile::EventType::ChannelPressure) {
                    auto pressure = spsc<MIDIFile::MIDIChannelPressure>(e);
                    int channel = pressure->channel;
                    channel += midiPort * 16;
                    u_up<ChannelEvent> n1 = mkup<ChannelPressure>(pressure->value / 127.0f);
                    mixerSequence->postToSequence(channel, std::move(n1), delay);
                } else if (et == MIDIFile::EventType::ChannelControl) {
                    auto control = spsc<MIDIFile::MIDIChannelControl>(e);
                    int channel = control->channel;
                    channel += midiPort * 16;
                    u_up<ChannelEvent> n1 = mkup<ChannelControl>(control->control, control->value);
                    mixerSequence->postToSequence(channel, std::move(n1), delay);
                } else if (et == MIDIFile::EventType::ProgramChange) {
                    auto setInstrument = spsc<MIDIFile::MIDIProgramChange>(e);
                    int channel = setInstrument->channel;
                    channel += midiPort * 16;
                    u_up<ChannelEvent> n1 = mkup<ProgramChange>(setInstrument->num);
                    mixerSequence->postToSequence(channel, std::move(n1), delay);
                } else if (et == MIDIFile::EventType::Sysex) {
                    auto sys = spsc<MIDIFile::SysexMessage>(e);
                    auto &b = sys->b;
                    if (isGS) {
                        static UByteArray header = UByteArray({0x41, 0x10, 0x42, 0x12, 0x40});
                        auto aa = Arrays::copyOf(b, 5);
                        if (Arrays::equals(header, aa)) {
                            if (b.length == 10) {
                                if (b[6] == 0x15 && b[7] <= 0x02) {
                                    int chan = b[5] & 0x0F;
                                    chan = chan >= 0x0a ? chan : (chan == 0 ? 9 : chan - 1);
                                    if (b[7] != 0) {
                                        System::out->println(String("GS: Mapped Ch ") + chan + " To DrumSet");
                                        u_up<ChannelEvent> n1 = mkup<DrumChannel>(true);
                                        mixerSequence->postToSequence(chan, std::move(n1), delay);
                                    }
                                }
                            }
                        }
                    }
                } else if (et == MIDIFile::EventType::FF) {
                    auto ffMessage = spsc<MIDIFile::FFMessage>(e);
                    if (ffMessage->type == 0x51) {
                        float newTick = ffMessage->quarterNoteDurationMicroSeconds / (float)midiSequence->ticksForQuarterNote / 1000000.0f;
                        u_up<ChannelEvent> ce = mkup<TickChange>(delayTicks, newTick);
                        ce->startAtTime = delay;
                        ticks.emplace_back(std::move(ce));
                    } else if (ffMessage->type == 0x21) {
                        midiPort = ffMessage->b[0];
                        System::out->printf("MIDI File Port: %d\n", midiPort);
                    }
                }
            }
        }
        mixerSequence->sortPosted();
        return mixerSequence;
    } catch (...) {
        return nullptr;
    }
}
NoteProcPtr SynthUtil::getDefault() {
    return AmpBuilder()
        .src(KarplusStrongBuilder().burst(SimpleWaveTable::Piano_Wave).alpha(0.7).build())
        .detune(3, 0.01, 0)
        .biquadEnvVel(70, 127, 1, LOWPASS)
        .ADSR(5, 5000, 0, false, 100, Pow(-5), Pow(8), Pow(5))
        .build();
}
u_up<ChannelEvent> SynthUtil::MIDIBytes2Event(uint8_t ty, uint8_t data1, uint8_t data2) {
    int type = ty & 0b11110000;
    int channelID = ty & 0b1111;
    switch (type) {
        case 0x80:
            return mkup<NoteOff>(channelID, data1 & 0xff, (data2 & 0xff) / 127.0f);
        case 0x90:
            return mkup<NoteOn>(channelID, data1 & 0xff, (data2 & 0xff) / 127.0f);
        case 0xa0:
            return mkup<NotePressure>(channelID, (data1 & 0xff), (data2 & 0xff) / 127.0f);
        case 0xb0:
            return mkup<ChannelControl>(channelID, data1 & 0xff, data2 & 0xff);
        case 0xc0:
            return mkup<ProgramChange>(channelID, data1 & 0xff);
        case 0xd0:
            return mkup<ChannelPressure>(channelID, (data2 & 0xff) / 127.0f);
        case 0xe0:
            return mkup<ChannelPitchBend>(channelID, (((data1 & 0x7f) | ((data2 & 0x7f) << 7)) - 8192.0f) / 8191.0f);
        case 0xf0:
            break;
    }
    return nullptr;
}
void SynthUtil::sendMIDIBytes(IMixer *mixer, uint8_t ty, uint8_t data1, uint8_t data2) { sendMIDIBytes(mixer, ty, data1, data2, Mixer::DEFAULT_MIDI_CHANNEL_GROUP_NAME); }
void SynthUtil::sendMIDIBytes(IMixer *mixer, uint8_t ty, uint8_t data1, uint8_t data2, const String &groupName) {
    auto event = MIDIBytes2Event(ty, data1, data2);
    if (event == nullptr) return;
    event->groupName = groupName;
    mixer->sendInstantEvent(std::move(event));
}
void SynthUtil::sendMIDIEvent(u_up<ChannelEvent> event, const String &deviceName) {
    if (callback != nullptr) (*callback)(deviceName, Event2MIDIBytes(std::move(event)));
}
uint64_t SynthUtil::MergeMIDIBytes(uint8_t ty, uint8_t data1, uint8_t data2) { return (uint64_t)(ty & 0xFF) | ((uint64_t)(data1 & 0x7F) << 8) | ((uint64_t)(data2 & 0x7F) << 16); }
uint64_t SynthUtil::Event2MIDIBytes(u_up<ChannelEvent> event) {
    uint8_t ch = event->channelID & 0b1111;
    switch (event->getType()) {
        case EventType::NOTE_ON: {
            NoteOn &ev = static_cast<NoteOn &>(*event);
            return MergeMIDIBytes(0x90 | ch, ev.id, static_cast<uint8_t>(Util::clamp(ev.velocity * 127.0, 0.0, 127.0)));
        }
        case EventType::NOTE_OFF: {
            NoteOff &ev = static_cast<NoteOff &>(*event);
            return MergeMIDIBytes(0x80 | ch, ev.id, static_cast<uint8_t>(Util::clamp(ev.velocity * 127.0, 0.0, 127.0)));
        }
        case EventType::CHANNEL_PITCH_BEND: {
            ChannelPitchBend &ev = static_cast<ChannelPitchBend &>(*event);
            uint32_t v = Util::clamp(ev.value * 8191.0 + 8192.0, 0.0, 16383.0);
            return MergeMIDIBytes(0xe0 | ch, v & 0x7f, (v >> 7) & 0x7f);
        }
        case EventType::NOTE_PRESSURE: {
            NotePressure &ev = static_cast<NotePressure &>(*event);
            return MergeMIDIBytes(0xa0 | ch, ev.id, static_cast<uint8_t>(Util::clamp(ev.velocity * 127.0, 0.0, 127.0)));
        }
        case EventType::CHANNEL_CONTROL: {
            ChannelControl &ev = static_cast<ChannelControl &>(*event);
            return MergeMIDIBytes(0xb0 | ch, ev.control, ev.value);
        }

        case EventType::CHANNEL_PRESSURE: {
            ChannelPressure &ev = static_cast<ChannelPressure &>(*event);
            return MergeMIDIBytes(0xd0 | ch, static_cast<uint8_t>(Util::clamp(ev.value * 127.0, 0.0, 127.0)), 0);
        }
        case EventType::CHANNEL_PROGRAM_CHANGE: {
            ProgramChange &ev = static_cast<ProgramChange &>(*event);
            return MergeMIDIBytes(0xc0 | ch, ev.id, 0);
        }
        default:
            return 0;
    }
}
void SynthUtil::setMIDICallback(MIDICallback c) { callback = c; }
FixedRandom::FixedRandom(const SampleArray &data) {
    this->data = data;
    this->index = 0;
}
FixedRandom::FixedRandom() {
    this->data = SynthUtil::NOISE;
    this->index = 0;
}
u_sample FixedRandom::next() {
    u_sample d = data[index];
    index = (index + 1) % data.length;
    return d;
}
SampleArray SynthUtil::noise(u_index length, u_sample_rate sampleRate, u_freq f1, u_freq f2) {
    SampleArray randomData(length);
    IIR iir;
    IIRUtil::design_butterworth(iir.aCoeff, iir.bCoeff, ButterworthParams{FilterPassType::BANDPASS, f1, f2, sampleRate, 2});
    iir.init(sampleRate);
    Random random(5319539547595419742L);
    for (u_index i = 0; i < length; i++) {
        randomData[i] = iir.procDsp(random.nextGaussian());
    }
    return randomData;
}
void SynthUtil::deleteStatic() { NOISE = nullptr; }
u_sp<MixerSequence> SynthUtil::parseXM(InputStream &inputStream) {
    u_sp<MixerSequence> mixerSequence = mksp<MixerSequence>();
    u_sp<XMFile::Module> modulep = XMFile::parse(inputStream);
    if (modulep == nullptr) return nullptr;
    XMFile::Module &module1 = *modulep;
    if (module1.num_channels <= 0) return nullptr;
    double time = 0;
    double ticksPerSecond = module1.bpm > 0 ? module1.bpm * 0.4 : 125.0 * 0.4;
    int currentSpeed = module1.tempo > 0 ? module1.tempo : 6;
    double rowsPerSecond = ticksPerSecond / currentSpeed;
    for (u_index i = 0; i < module1.num_channels; i++) {
        s_midichannel_id channel = trackerChannelToMixerChannel(i);
        auto event = mkup<ChannelControl>(MIDIFile::CC::MONO_MODE, 127);
        mixerSequence->postToSequence(channel, std::move(event), 0);
        auto event2 = mkup<DrumChannel>(false);
        mixerSequence->postToSequence(channel, std::move(event2), 0);
    }
    IntArray notePrevInstrument(module1.num_channels);
    IntArray lastEffectState(module1.num_channels);
    IntArray lastModulation(module1.num_channels);
    IntArray channelHasActiveNote(module1.num_channels);
    // 在模式索引表查找
    int nextPatternBreak = -1;  // 模式跳出，-1禁用，>=0执行跳转
    for (u_index patternTableIndex = 0; patternTableIndex < module1.song_length && patternTableIndex < module1.pattern_table.length; patternTableIndex++) {
        int patternIndex = module1.pattern_table[patternTableIndex];  // 模式索引
        if (patternIndex < 0 || patternIndex >= static_cast<int>(module1.patterns.size())) continue;
        XMFile::Pattern &pattern = module1.patterns[patternIndex];  // 根据模式索引获取模式
        u_index row;
        if (nextPatternBreak == -1) {
            row = 0;
        } else {
            row = nextPatternBreak;
            nextPatternBreak = -1;
        }
        // 该模式的行
        for (; row < pattern.num_rows; row++) {
            if (nextPatternBreak >= 0) {
                break;
            }
            time += 1.0 / rowsPerSecond;
            // 模块的通道数
            for (u_index channelI = 0; channelI < module1.num_channels; channelI++) {
                u_index slotIndex = row * module1.num_channels + channelI;  // 槽位索引=模块通道数*行索引+当前通道
                if (slotIndex >= pattern.slots.size()) continue;
                int channel = trackerChannelToMixerChannel(channelI);
                XMFile::PatternSlot &s = pattern.slots[slotIndex];  // 从模式获取槽位
                if (s.instrument > 0 && notePrevInstrument[channelI] != s.instrument) {
                    u_up<ChannelEvent> channelEvent = mkup<ProgramChange>(s.instrument - 1);
                    mixerSequence->postToSequence(channel, std::move(channelEvent), time);
                    // channelEvent=new
                    // ChannelControl(MIDIFile::CC::RESET_MUTE_ALL_NOTES, 127);
                    // mixerSequence->postToSequence(channel, channelEvent,
                    // time);
                    notePrevInstrument[channelI] = s.instrument;
                }
                uint32_t vv = static_cast<uint32_t>(s.volume_column & 0xff) << 16;
                vv |= static_cast<uint32_t>(s.effect_type & 0xff) << 8;
                vv |= static_cast<uint32_t>(s.effect_param & 0xff);
                // Internal effect state only needs a new event when it actually
                // changes. Empty rows used to emit one CC per channel per row,
                // which produced hundreds of thousands of useless events.
                if (static_cast<uint32_t>(lastEffectState[channelI]) != vv) {
                    u_up<ChannelEvent> channelEvent = mkup<ChannelControl>(256, vv);
                    mixerSequence->postToSequence(channel, std::move(channelEvent), time);
                    lastEffectState[channelI] = static_cast<int>(vv);
                }

                if (s.effect_type != 0 || s.effect_param != 0) {
                    switch (s.effect_type) {
                        case XMFile::EffectType::VIBRATO: {
                            if (lastModulation[channelI] != s.effect_param) {
                                u_up<ChannelEvent> channelEvent = mkup<ChannelControl>(MIDIFile::CC::MODULATION, s.effect_param);
                                mixerSequence->postToSequence(channel, std::move(channelEvent), time);
                                lastModulation[channelI] = s.effect_param;
                            }
                        } break;
                        case XMFile::EffectType::TREMOLO: {
                            if (lastModulation[channelI] != s.effect_param) {
                                u_up<ChannelEvent> channelEvent = mkup<ChannelControl>(MIDIFile::CC::MODULATION, s.effect_param);
                                mixerSequence->postToSequence(channel, std::move(channelEvent), time);
                                lastModulation[channelI] = s.effect_param;
                            }
                        } break;
                        case XMFile::EffectType::PATTERN_BREAK: {
                            nextPatternBreak = s.effect_param & 0x3F;
                        } break;
                    }
                }
                if (s.effect_type == XMFile::EffectType::SET_SPEED) {
                    if (s.effect_param >= 32) {
                        ticksPerSecond = s.effect_param * 0.4;
                    } else if (s.effect_param > 0) {
                        currentSpeed = s.effect_param;
                    }
                    if (!std::isfinite(ticksPerSecond) || ticksPerSecond <= 0) ticksPerSecond = 50;
                    if (currentSpeed <= 0) currentSpeed = 6;
                    // A BPM change must also update rowsPerSecond; otherwise Fxx
                    // tempo commands are ignored until the next speed change.
                    rowsPerSecond = ticksPerSecond / currentSpeed;
                }
                if (s.note > 0 && s.note < 97) {
                    // Tracker notes are valid even when no new instrument is specified.
                    // This is essential for tone portamento / legato-style effects where
                    // only the target note changes and the current instrument is reused.
                    u_up<ChannelEvent> channelEvent = mkup<NoteOn>(s.note - 1, 1);
                    mixerSequence->postToSequence(channel, std::move(channelEvent), time);
                    channelHasActiveNote[channelI] = 1;
                } else if (s.note == 97 || s.note == 253 || s.note == 254 || s.note == 255) {
                    if (channelHasActiveNote[channelI]) {
                        u_up<ChannelEvent> channelEvent = mkup<ChannelControl>(MIDIFile::CC::ALL_NOTES_OFF, 127);
                        mixerSequence->postToSequence(channel, std::move(channelEvent), time);
                        channelHasActiveNote[channelI] = 0;
                    }
                }
            }
        }
    }
    time += 1.0 / rowsPerSecond;
    for (u_index channelI = 0; channelI < module1.num_channels; channelI++) {
        int channel = trackerChannelToMixerChannel(channelI);
        u_up<ChannelEvent> channelEvent = mkup<ChannelControl>(MIDIFile::CC::ALL_NOTES_OFF, 127);
        mixerSequence->postToSequence(channel, std::move(channelEvent), time);
    }
    mixerSequence->setInstrument(mksp<XMInstrument>(modulep));
    mixerSequence->sortPosted();
    return mixerSequence;
}
std::vector<u_sp<MixerSequence>> SynthUtil::parseMO3(InputStream &inputStream) {
    std::vector<u_sp<MixerSequence>> result;
    try {
        u_sp<XMFile::Module> modulep = MO3File::parse(inputStream);
        if (modulep == nullptr) return result;
        XMFile::Module &module = *modulep;
        if (module.num_channels <= 0 || module.patterns.empty()) return result;

        // Detect empty patterns. In multi-subsong MO3 files an empty pattern is
        // used as a separator between subsongs in the order list.
        std::vector<bool> emptyPattern(module.patterns.size(), true);
        for (size_t pi = 0; pi < module.patterns.size(); pi++) {
            XMFile::Pattern &pat = module.patterns[pi];
            if (pat.num_rows > 0 && !pat.slots.empty()) {
                for (const XMFile::PatternSlot &s : pat.slots) {
                    if (s.note != 0 || s.instrument != 0 || s.volume_column != 0 || s.effect_type != 0 || s.effect_param != 0) {
                        emptyPattern[pi] = false;
                        break;
                    }
                }
            }
        }

        // A MO3/IT order list can contain multiple subsongs separated by
        // blank/separator orders. Split those into independent MixerSequences.
        std::vector<std::vector<int>> orderSequences;
        std::vector<int> current;
        for (u_index i = 0; i < module.song_length && i < module.pattern_table.length; i++) {
            int p = module.pattern_table[i];
            if (p >= 0 && p < static_cast<int>(module.patterns.size()) && !emptyPattern[p]) {
                current.push_back(p);
            } else if (!current.empty()) {
                orderSequences.push_back(current);
                current.clear();
            }
        }
        if (!current.empty()) orderSequences.push_back(current);
        if (orderSequences.empty()) orderSequences.emplace_back();

        auto buildSequence = [&](const std::vector<std::vector<int>> &sections, bool insertInternalAllNotesOff) -> u_sp<MixerSequence> {
            u_sp<MixerSequence> mixerSequence = mksp<MixerSequence>();
            double time = 0;
            double ticksPerSecond = module.bpm * 0.4;
            if (ticksPerSecond <= 0) ticksPerSecond = 125 * 0.4;
            int currentSpeed = module.tempo > 0 ? module.tempo : 6;
            double rowsPerSecond = ticksPerSecond / currentSpeed;

            for (u_index channelI = 0; channelI < module.num_channels; channelI++) {
                s_midichannel_id channel = trackerChannelToMixerChannel(channelI);
                auto event = mkup<ChannelControl>(MIDIFile::CC::MONO_MODE, 127);
                mixerSequence->postToSequence(channel, std::move(event), 0);
                auto event2 = mkup<DrumChannel>(false);
                mixerSequence->postToSequence(channel, std::move(event2), 0);
            }

            IntArray notePrevInstrument(module.num_channels);
            IntArray lastEffectState(module.num_channels);
            IntArray lastModulation(module.num_channels);
            IntArray channelHasActiveNote(module.num_channels);
            int nextPatternBreak = -1;

            for (size_t sectionIndex = 0; sectionIndex < sections.size(); sectionIndex++) {
                if (sectionIndex > 0) {
                    if (insertInternalAllNotesOff) {
                        time += 1.0 / rowsPerSecond;
                        // Close every channel between subsongs, including notes
                        // still in release/envelope tails, so the next subsong
                        // starts without leftover sound.
                        for (u_index channelI = 0; channelI < module.num_channels; channelI++) {
                            u_up<ChannelEvent> channelEvent = mkup<ChannelControl>(MIDIFile::CC::ALL_NOTES_OFF, 127);
                            mixerSequence->postToSequence(trackerChannelToMixerChannel(channelI), std::move(channelEvent), time);
                        }
                    }
                    // Each subsong starts from the module's default tracker state.
                    for (u_index channelI = 0; channelI < module.num_channels; channelI++) {
                        notePrevInstrument[channelI] = 0;
                        lastEffectState[channelI] = 0;
                        lastModulation[channelI] = 0;
                        channelHasActiveNote[channelI] = 0;
                    }
                    nextPatternBreak = -1;
                    ticksPerSecond = module.bpm * 0.4;
                    if (ticksPerSecond <= 0) ticksPerSecond = 125 * 0.4;
                    currentSpeed = module.tempo > 0 ? module.tempo : 6;
                    rowsPerSecond = ticksPerSecond / currentSpeed;
                }

                const auto &orderSequence = sections[sectionIndex];
                for (size_t orderIndex = 0; orderIndex < orderSequence.size(); orderIndex++) {
                    int patternIndex = orderSequence[orderIndex];
                    XMFile::Pattern &pattern = module.patterns[patternIndex];
                    u_index row;
                    if (nextPatternBreak == -1) {
                        row = 0;
                    } else {
                        row = nextPatternBreak;
                        nextPatternBreak = -1;
                        if (row >= static_cast<u_index>(pattern.num_rows)) row = 0;
                    }
                    for (; row < static_cast<u_index>(pattern.num_rows); row++) {
                        if (nextPatternBreak >= 0) break;
                        time += 1.0 / rowsPerSecond;
                        for (u_index channelI = 0; channelI < module.num_channels; channelI++) {
                            u_index slotIndex = row * module.num_channels + channelI;
                            if (slotIndex >= pattern.slots.size()) continue;
                            int channel = trackerChannelToMixerChannel(channelI);
                            XMFile::PatternSlot &s = pattern.slots[slotIndex];

                            if (s.instrument > 0 && notePrevInstrument[channelI] != s.instrument) {
                                u_up<ChannelEvent> channelEvent = mkup<ProgramChange>(s.instrument - 1);
                                mixerSequence->postToSequence(channel, std::move(channelEvent), time);
                                notePrevInstrument[channelI] = s.instrument;
                            }

                            uint32_t vv = (static_cast<uint32_t>(s.volume_column & 0xff) << 16);
                            vv |= static_cast<uint32_t>(s.effect_type & 0xff) << 8;
                            vv |= static_cast<uint32_t>(s.effect_param & 0xff);
                            if (static_cast<uint32_t>(lastEffectState[channelI]) != vv) {
                                u_up<ChannelEvent> channelEvent = mkup<ChannelControl>(256, vv);
                                mixerSequence->postToSequence(channel, std::move(channelEvent), time);
                                lastEffectState[channelI] = static_cast<int>(vv);
                            }

                            if (s.effect_type != 0 || s.effect_param != 0) {
                                switch (s.effect_type) {
                                    case XMFile::EffectType::VIBRATO:
                                    case XMFile::EffectType::TREMOLO: {
                                        if (lastModulation[channelI] != s.effect_param) {
                                            u_up<ChannelEvent> mod = mkup<ChannelControl>(MIDIFile::CC::MODULATION, s.effect_param);
                                            mixerSequence->postToSequence(channel, std::move(mod), time);
                                            lastModulation[channelI] = s.effect_param;
                                        }
                                    } break;
                                    case XMFile::EffectType::PATTERN_BREAK: {
                                        nextPatternBreak = s.effect_param & 0x3F;
                                    } break;
                                }
                            }
                            if (s.effect_type == XMFile::EffectType::SET_SPEED) {
                                if (s.effect_param >= 32) {
                                    ticksPerSecond = s.effect_param * 0.4;
                                } else if (s.effect_param > 0) {
                                    currentSpeed = s.effect_param;
                                }
                                if (!std::isfinite(ticksPerSecond) || ticksPerSecond <= 0) ticksPerSecond = 50;
                                if (currentSpeed <= 0) currentSpeed = 6;
                                rowsPerSecond = ticksPerSecond / currentSpeed;
                            }
                            // XM note 97 is Key Off, 253/254/255 are Note Cut/Fade;
                            // they must not be treated as playable notes (<=120 would
                            // swallow 97 and produce a stray NoteOn instead of fadeout).
                            if (s.note >= 1 && s.note < 97) {
                                u_up<ChannelEvent> noteOn = mkup<NoteOn>(s.note - 1, 1);
                                mixerSequence->postToSequence(channel, std::move(noteOn), time);
                                channelHasActiveNote[channelI] = 1;
                            } else if (s.note == 97 || s.note == 253 || s.note == 254 || s.note == 255) {
                                if (channelHasActiveNote[channelI]) {
                                    u_up<ChannelEvent> noteOff = mkup<ChannelControl>(MIDIFile::CC::ALL_NOTES_OFF, 127);
                                    mixerSequence->postToSequence(channel, std::move(noteOff), time);
                                    channelHasActiveNote[channelI] = 0;
                                }
                            }
                        }
                    }
                }
            }

            mixerSequence->setInstrument(mksp<XMInstrument>(modulep));
            mixerSequence->sortPosted();
            return mixerSequence;
        };

        // [0] is the complete medley of all subsongs, separated only by
        // ALL_NOTES_OFF at internal boundaries. [1...] are individual subsongs
        // and do not get an extra ALL_NOTES_OFF at their ends.
        result.push_back(buildSequence(orderSequences, true));
        for (const auto &orderSequence : orderSequences) {
            result.push_back(buildSequence(std::vector<std::vector<int>>{orderSequence}, false));
        }
    } catch (...) {
        result.clear();
    }
    return result;
}
bool SynthUtil::isInstrumentProviderSustainable(s_program_id program) {
    return (program >= MIDIFile::Instruments::ORGAN_HAMMOND_ORGAN && program <= MIDIFile::Instruments::ORGAN_TANGO_ACCORDIAN) ||
           (program >= MIDIFile::Instruments::GUITAR_OVERDRIVEN_GUITAR && program <= MIDIFile::Instruments::GUITAR_GUITAR_HARMONICS) ||
           (program >= MIDIFile::Instruments::SOLO_STRING_VIOLIN && program <= MIDIFile::Instruments::SOLO_STRING_TREMOLO_STRINGS) ||
           (program >= MIDIFile::Instruments::ENSEMBLE_STRING_ENSEMBLE_1 && program <= MIDIFile::Instruments::ENSEMBLE_SYNTH_VOICE) ||
           (program >= MIDIFile::Instruments::BRASS_TRUMPET && program <= MIDIFile::Instruments::BRASS_SYNTH_BRASS_2) ||
           (program >= MIDIFile::Instruments::REED_SOPRANO_SAX && program <= MIDIFile::Instruments::REED_CLARINET) ||
           (program >= MIDIFile::Instruments::PIPE_PICCOLO && program <= MIDIFile::Instruments::PIPE_OCARINA) ||
           (program >= MIDIFile::Instruments::LEAD_SQUARE && program <= MIDIFile::Instruments::LEAD_BASS_LEAD) ||
           (program >= MIDIFile::Instruments::PAD_NEW_AGE && program <= MIDIFile::Instruments::PAD_SWEEP) ||
           (program >= MIDIFile::Instruments::ETHNIC_BAGPIPE && program <= MIDIFile::Instruments::ETHNIC_FIDDLE);
}
SampleArray SynthUtil::NOISE = SynthUtil::noise(96000, 48000, 20, 20000);
SynthUtil::MIDICallback SynthUtil::callback = nullptr;
