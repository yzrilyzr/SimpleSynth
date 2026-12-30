#pragma once
#include "interface/NoteProcessor.h"

namespace yzrilyzr_simplesynth {
ECLASS(Pulse, public NoteProcessor) {
   private:
    u_normal_01 width;
    u_normal_01 rise;
    u_normal_01 fall;
    u_normal_01 delay;

   public:
    Pulse() : Pulse(.3f, 0.2f, 0.2f, 0) {}
    Pulse(u_normal_01 width, u_normal_01 rise, u_normal_01 fall, u_normal_01 delay) {
        this->width = width;
        this->rise = rise;
        this->fall = fall;
        this->delay = delay;
    }
    u_sample getAmp(const Note& note) const override;
    void cc(ChannelConfig & cfg, ChannelControl & cc) override;
    NoteProcPtr clone() const override;
    yzrilyzr_lang::String toString() const override;
    void onRegisterParam()override;
    U_CLASS_INFO(Pulse)
};
}  // namespace yzrilyzr_simplesynth