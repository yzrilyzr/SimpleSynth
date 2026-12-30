#pragma once
#include <unordered_map>

#include "events/ChannelEvent.h"
#include "interface/InstrumentProvider.h"

namespace yzrilyzr_simplesynth {
class IMixer;
struct SequenceEventWrapper {
    u_up<ChannelEvent> event;
    u_index index;
};
bool compareMixerEvents(const SequenceEventWrapper& a, const SequenceEventWrapper& b);

EBCLASS(MixerSequence) {
   private:
    u_sp<InstrumentProvider> instrument = nullptr;

   public:
    std::unordered_map<s_midichannel_id, std::vector<SequenceEventWrapper>> channelEvents;
    void postToSequence(s_midichannel_id channel, u_up<ChannelEvent> n1, u_time startAt);
    void sortPosted();
    void postToMixer(IMixer * mixer, u_time startDelay) const;
    void postToMixer(IMixer * mixer, u_time startDelay, u_time sequenceOffset, const yzrilyzr_lang::String& groupName) const;
    void postToMixer(IMixer * mixer, u_time startDelay, const yzrilyzr_lang::String& groupName) const;
    void setInstrument(u_sp<InstrumentProvider> midiInstrument);
    u_sp<InstrumentProvider> getInstrument() const;
    u_time getDuration() const;
};
}  // namespace yzrilyzr_simplesynth