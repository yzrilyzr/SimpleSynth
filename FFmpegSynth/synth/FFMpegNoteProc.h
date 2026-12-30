#pragma once
#include "dsp/RingBuffer.h"
#include "interface/NoteProcessor.h"

namespace yzrilyzr_simplesynth {
class FFMpegDecoder;
ECLASS(FFMpegNoteProc, public NoteProcessor) {
   private:
    FFMpegDecoder* decoder;
    int program;
    u_sample_rate dstSampleRate;
    u_phase phase;
    u_phase phaseDelta;
    u_sample nextSample = 0;
    int resampleFilled = 0;
    yzrilyzr_dsp::RingBufferSample resample;

   public:
    FFMpegNoteProc(FFMpegDecoder * decoder, int program);
    void init(ChannelConfig & cfg) override;
    void postProcess(u_sample * input, u_index length) override;
    u_sample getAmp(const Note& note) const override;
    NoteProcPtr clone() const override;
};
}  // namespace yzrilyzr_simplesynth
