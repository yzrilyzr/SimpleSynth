#include "MixerSequence.h"

#include <algorithm>

#include "Mixer.h"
#include "interface/IMixer.h"
#include "lang/Math.h"

using namespace yzrilyzr_collection;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_simplesynth;
void MixerSequence::postToSequence(s_midichannel_id channel, u_up<ChannelEvent> n1, u_time startAt) {
    n1->startAtTime = startAt;
    n1->channelID = channel;
    auto it = channelEvents.find(channel);
    if (it == channelEvents.end()) {
        it = channelEvents.emplace(channel, std::vector<SequenceEventWrapper>()).first;
    }
    it->second.emplace_back(SequenceEventWrapper{std::move(n1), static_cast<u_index>(it->second.size())});
}
bool yzrilyzr_simplesynth::compareMixerEvents(const SequenceEventWrapper &a, const SequenceEventWrapper &b) {
    if (a.event->startAtTime != b.event->startAtTime) {
        // 时间不同：按时间排序
        return a.event->startAtTime < b.event->startAtTime;
    } else {
        // 时间相同：按原始索引排序（保持输入时的顺序）
        return a.index < b.index;
    }
}
void MixerSequence::sortPosted() {
    for (auto &entry : channelEvents) {
        auto &ch = entry.second;
        std::sort(ch.begin(), ch.end(), compareMixerEvents);
    }
}
void MixerSequence::postToMixer(IMixer *mixer, u_time startDelay) const { postToMixer(mixer, startDelay, Mixer::DEFAULT_MIDI_CHANNEL_GROUP_NAME); }
void MixerSequence::postToMixer(IMixer *mixer, u_time startDelay, const String &groupName) const { postToMixer(mixer, startDelay, 0, groupName); }
void MixerSequence::postToMixer(IMixer *mixer, u_time startDelay, u_time sequenceOffset, const String &groupName) const {
    if (instrument != nullptr) mixer->getGlobalConfig().setInstrumentProvider(instrument);
    mixer->postSequence(*this, startDelay, sequenceOffset, groupName);
}

void MixerSequence::setInstrument(u_sp<InstrumentProvider> midiInstrument) { this->instrument = midiInstrument; }
u_sp<InstrumentProvider> MixerSequence::getInstrument() const { return this->instrument; }
u_time MixerSequence::getDuration() const {
    u_time maxTime = 0;
    for (auto &entry : channelEvents) {
        s_midichannel_id index = entry.first;
        auto &events = entry.second;
        for (auto &eventw : events) {
            maxTime = Math::max(eventw.event->startAtTime, maxTime);
        }
    }
    return maxTime;
}
