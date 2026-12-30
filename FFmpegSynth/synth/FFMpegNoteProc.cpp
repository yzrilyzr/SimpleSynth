#include "FFMpegNoteProc.h"

#include "dsp/InterpolateFunction.h"
#include "instrument/FFMpegDecoder.h"

using namespace yzrilyzr_lang;
using namespace yzrilyzr_array;
using namespace yzrilyzr_util;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_collection;

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/opt.h>
}
using namespace yzrilyzr_simplesynth;
// FFMpegNoteProc 实现
FFMpegNoteProc::FFMpegNoteProc(FFMpegDecoder* decoder, int program) : decoder(decoder), program(program), resample(4) {}

void FFMpegNoteProc::init(ChannelConfig& cfg) {
    dstSampleRate = cfg.sampleRate;
    phaseDelta = (float)decoder->srcSampleRate / dstSampleRate;
    phase = 0;
    resampleFilled = 0;
    resample.ensureCapacity(static_cast<u_index>(4));
}

void FFMpegNoteProc::postProcess(u_sample* input, u_index length) {
    auto& buf = *decoder->pcmBuffer[program];
    // 与解码线程的写入、seek 的 reset 串行化，避免读到正在被 compact/reset 的缓冲
    std::unique_lock<std::mutex> lock(decoder->compactLock);
    if (buf.getWritePointer() > 48000) {
        buf.compact();
    }

    if (decoder->srcSampleRate == dstSampleRate) {
        // 下溢时 read(T*,off,len) 会截断，剩余部分必须清零，否则沿用上次输出产生爆音
        u_index got = buf.read(input, 0, length);
        if (got < length) memset(input + got, 0, (length - got) * sizeof(u_sample));
        return;
    }
    // phase 表示当前插值点在源采样序列中的小数位置。
    // 每次输出需要 phaseDelta = src/dst 个源采样；不足 1 个时靠历史样本插值。
    for (u_index i = 0; i < length; i++) {
        bool starved = false;
        while (phase >= 1.0) {
            if (!buf.read(nextSample)) {
                // 源缓冲下溢：phase 留在 >=1 会让 cubicSpline 外推发散成爆音尖峰。
                // 直接输出静音并归一化 phase，等源数据补齐后再恢复。
                starved = true;
                phase = 0;
                resampleFilled = 0;
                break;
            }
            resample.write(nextSample);
            if (resampleFilled < 4) resampleFilled++;
            phase -= 1.0;
        }
        if (starved) {
            input[i] = 0.0f;
        } else if (resampleFilled >= 4) {
            u_sample y3 = resample.getFromNewest(0);  // 最新
            u_sample y2 = resample.getFromNewest(1);
            u_sample y1 = resample.getFromNewest(2);
            u_sample y0 = resample.getFromNewest(3);  // 最旧
            input[i] = InterpolateFunction::cubicSpline(phase, 0, y0, y1, y2, y3);
        } else {
            // 预热未完成：用最新样本保持，避免读到未初始化的环形槽产生尖峰
            input[i] = resampleFilled > 0 ? resample.getFromNewest(0) : 0.0f;
        }
        phase += phaseDelta;
    }
}

u_sample FFMpegNoteProc::getAmp(const Note& note) const { return 0; }
NoteProcPtr FFMpegNoteProc::clone() const{ return nullptr; }