#include "FFMpegDecoder.h"

#include "events/ChannelEvent.h"
#include "interface/IMixer.h"
#include "lang/Thread.h"
#include "synth/FFMpegNoteProc.h"
#include "util/MIDIFile.h"


extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/opt.h>
}

using namespace yzrilyzr_io;
using namespace yzrilyzr_lang;
using namespace yzrilyzr_util;
using namespace yzrilyzr_array;

using namespace yzrilyzr_simplesynth;
// 回调函数实现
static int FFMpegDecoder_read_packet(void *opaque, uint8_t *buf, int buf_size) {
    FFMpegDecoder *dec = static_cast<FFMpegDecoder *>(opaque);
    auto arr = UByteArray::wrap_ref(buf, buf_size);
    if (dec->randomFile) return dec->randomFile->read(arr);
    return dec->inputStream->read(arr);
}

// FFmpeg 通过 AVIO 的 seek 回调完成按时间跳转（内部换算成字节偏移）。
// 只有 RandomAccessFile 输入支持定位；ByteArrayInputStream 等内存流返回 -1。
static int64_t FFMpegDecoder_seek(void *opaque, int64_t offset, int whence) {
    FFMpegDecoder *dec = static_cast<FFMpegDecoder *>(opaque);
    if (!dec->randomFile) return -1;
    try {
        int64_t size = (int64_t)dec->randomFile->length();
        if (whence & AVSEEK_SIZE) return size;
        int mode = whence & ~(AVSEEK_SIZE | AVSEEK_FORCE);
        int64_t base = 0;
        if (mode == SEEK_SET) {
            base = 0;
        } else if (mode == SEEK_CUR) {
            base = (int64_t)dec->randomFile->getFilePointer();
        } else if (mode == SEEK_END) {
            base = size;
        } else {
            return -1;
        }
        int64_t target = base + offset;
        if (target < 0 || target > size) return -1;
        dec->randomFile->seek((u_index)target);
        return target;
    } catch (...) {
        return -1;
    }
}

// FFMpegDecoder 实现
FFMpegDecoder::FFMpegDecoder(u_sp<InputStream> ins) : inputStream(std::move(ins)) { init(); }

FFMpegDecoder::FFMpegDecoder(u_sp<RandomAccessFile> raf) : randomFile(std::move(raf)) { init(); }

void FFMpegDecoder::init() {
    static bool initialized = false;
    if (!initialized) {
        avformat_network_init();
        initialized = true;
    }

    try {
        streamSize = randomFile ? (int64_t)randomFile->length() : (int64_t)inputStream->available();
    } catch (...) {
        streamSize = 0;
    }

    const int ioBufferSize = 8192;
    ioBuffer = (uint8_t *)av_malloc(ioBufferSize);
    if (!ioBuffer) {
        throw RuntimeException("Failed to allocate IO buffer");
    }

    avioCtx = avio_alloc_context(ioBuffer, ioBufferSize, 0, this, FFMpegDecoder_read_packet, NULL,
                                 randomFile ? FFMpegDecoder_seek : NULL);
    if (!avioCtx) {
        av_free(ioBuffer);
        throw RuntimeException("AVIO Context Err");
    }

    formatCtx = avformat_alloc_context();
    formatCtx->pb = avioCtx;

    int ret = avformat_open_input(&formatCtx, "dummy", NULL, NULL);
    if (ret < 0) {
        char errBuf[AV_ERROR_MAX_STRING_SIZE] = {0};
        av_strerror(ret, errBuf, AV_ERROR_MAX_STRING_SIZE);
        throw RuntimeException(errBuf);
    }

    ret = avformat_find_stream_info(formatCtx, NULL);
    if (ret < 0) {
        throw RuntimeException("Failed to find stream info");
    }

    if (formatCtx->duration != AV_NOPTS_VALUE) {
        duration = formatCtx->duration / (double)AV_TIME_BASE;
    } else if (formatCtx->bit_rate > 0) {
        duration = (double)(streamSize * 8) / formatCtx->bit_rate;
    }

    audioStreamIndex = av_find_best_stream(formatCtx, AVMEDIA_TYPE_AUDIO, -1, -1, NULL, 0);
    if (audioStreamIndex < 0) {
        throw RuntimeException("No audio stream found");
    }
    AVStream *audio_stream = formatCtx->streams[audioStreamIndex];
    codecParams = audio_stream->codecpar;

    // 初始化缓冲区数组
    pcmBuffer = Array<u_sp<MemoryFIFOBuffer<u_sample>>>(codecParams->ch_layout.nb_channels);
    srcSampleRate = codecParams->sample_rate;

    for (int i = 0; i < pcmBuffer.length; i++) {
        pcmBuffer[i] = mksp<MemoryFIFOBuffer<u_sample>>();
    }
    const auto decoder = avcodec_find_decoder(codecParams->codec_id);
    if (!decoder) {
        throw RuntimeException("Decoder not found");
    }

    codecCtx = avcodec_alloc_context3(decoder);
    if (!codecCtx) {
        throw RuntimeException("Failed to allocate codec context");
    }

    ret = avcodec_parameters_to_context(codecCtx, codecParams);
    if (ret < 0) {
        throw RuntimeException("Failed to copy codec parameters");
    }

    ret = avcodec_open2(codecCtx, decoder, NULL);
    if (ret < 0) {
        throw RuntimeException("Failed to open codec");
    }
    packet = new AVPacket();
    av_init_packet(packet);
    packet->data = NULL;
    packet->size = 0;

    frame = av_frame_alloc();
    if (!frame) {
        throw RuntimeException("Failed to allocate frame");
    }
    workRunning = true;
    worker = std::make_unique<std::thread>(&FFMpegDecoder::decodeThread, this);
}
void FFMpegDecoder::decodeThread() {
    Thread::currentThread()->setName("FFMpeg Decoder Thread");
    while (workRunning) {
        bool dataShortage = false;
        for (int i = 0; i < pcmBuffer.length; i++) {
            // 维持更高的水位，避免离线导出时 mix 快速消费导致下溢爆音
            if (pcmBuffer[i]->available() < 24000) {
                dataShortage = true;
                break;
            }
        }
        if (!dataShortage) {
            Thread::sleep(1);
            continue;
        }
        std::unique_lock<std::mutex> ioGuard(ioLock);
        int res = requireData();
        if (res < 0) break;
    }
}
FFMpegDecoder::~FFMpegDecoder() {
    delete packet;
    workRunning = false;
    worker->join();
    av_frame_free(&frame);
    avcodec_free_context(&codecCtx);
    avformat_close_input(&formatCtx);
    if (avioCtx) {
        av_freep(&avioCtx->buffer);
        avio_context_free(&avioCtx);
    }
}

int FFMpegDecoder::requireData() {
    int readFrameLen = av_read_frame(formatCtx, packet);
    if (readFrameLen < 0) return readFrameLen;

    if (packet->stream_index == audioStreamIndex) {
        // 发送数据包到解码器
        int ret = avcodec_send_packet(codecCtx, packet);
        if (ret < 0) {
            std::cerr << "send_packet err" << std::endl;
            return ret;
        }

        // 循环接收解码后的帧
        while (ret >= 0) {
            ret = avcodec_receive_frame(codecCtx, frame);
            if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
                break;
            } else if (ret < 0) {
                std::cerr << "receive_frame err" << std::endl;
                break;
            }
            // 获取音频格式信息
            AVSampleFormat sample_fmt = codecCtx->sample_fmt;
            int bytes_per_sample = av_get_bytes_per_sample(sample_fmt);
            int is_planar = av_sample_fmt_is_planar(sample_fmt);
            int channels = frame->ch_layout.nb_channels;

            std::unique_lock<std::mutex> lock(compactLock);
            if (is_planar) {
                // 平面格式处理
                for (int ch = 0; ch < channels; ch++) {
                    uint8_t *channel_data = frame->data[ch];

                    for (int i = 0; i < frame->nb_samples; i++) {
                        // 方法1：直接读取特定格式的值
                        if (sample_fmt == AV_SAMPLE_FMT_S16P) {
                            int16_t *samples = (int16_t *)channel_data;
                            int16_t sample_value = samples[i];
                            // 转换为u_sample
                            u_sample sample = sample_value / 32768.0f;
                            pcmBuffer[ch]->write(sample);
                        } else if (sample_fmt == AV_SAMPLE_FMT_S32P) {
                            int32_t *samples = (int32_t *)channel_data;
                            u_sample sample = samples[i] / 2147483648.0f;
                            pcmBuffer[ch]->write(sample);
                        } else if (sample_fmt == AV_SAMPLE_FMT_FLTP) {
                            float *samples = (float *)channel_data;
                            float sample_value = samples[i];
                            pcmBuffer[ch]->write(sample_value);
                        } else if (sample_fmt == AV_SAMPLE_FMT_DBLP) {
                            double *samples = (double *)channel_data;
                            pcmBuffer[ch]->write(static_cast<u_sample>(samples[i]));
                        }
                    }
                }
            } else {
                // 交错格式处理
                uint8_t *interleaved_data = frame->data[0];

                for (int i = 0; i < frame->nb_samples; i++) {
                    for (int ch = 0; ch < channels; ch++) {
                        int sample_offset = (i * channels + ch) * bytes_per_sample;

                        if (sample_fmt == AV_SAMPLE_FMT_S16) {
                            int16_t *samples = (int16_t *)interleaved_data;
                            int16_t sample_value = samples[i * channels + ch];
                            u_sample sample = sample_value / 32768.0f;
                            pcmBuffer[ch]->write(sample);
                        } else if (sample_fmt == AV_SAMPLE_FMT_S32) {
                            int32_t *samples = (int32_t *)interleaved_data;
                            u_sample sample = samples[i * channels + ch] / 2147483648.0f;
                            pcmBuffer[ch]->write(sample);
                        } else if (sample_fmt == AV_SAMPLE_FMT_FLT) {
                            float *samples = (float *)interleaved_data;
                            pcmBuffer[ch]->write(samples[i * channels + ch]);
                        } else if (sample_fmt == AV_SAMPLE_FMT_DBL) {
                            double *samples = (double *)interleaved_data;
                            pcmBuffer[ch]->write(static_cast<u_sample>(samples[i * channels + ch]));
                        }
                    }
                }
            }
        }
    }

    av_packet_unref(packet);
    return 0;
}

NoteProcPtr FFMpegDecoder::get(s_bank_id bank, s_program_id program, u_sample_rate sampleRate) {
    if (program >= channelCount()) return nullptr;
    return mksp<FFMpegNoteProc>(this, program);
}

NoteProcPtr FFMpegDecoder::getDrumSet(s_bank_id bank, u_sample_rate sampleRate) { return nullptr; }

int FFMpegDecoder::channelCount() { return pcmBuffer.length; }

u_time FFMpegDecoder::getDuration() { return duration; }

bool FFMpegDecoder::seek(u_time seconds) {
    if (!randomFile || !formatCtx || !codecCtx || audioStreamIndex < 0 || streamSize <= 0) return false;
    if (seconds < 0) seconds = 0;
    std::unique_lock<std::mutex> ioGuard(ioLock);
    int64_t ts = (int64_t)(seconds * (u_time)AV_TIME_BASE);
    int ret = avformat_seek_file(formatCtx, -1, INT64_MIN, ts, ts, AVSEEK_FLAG_BACKWARD);
    if (ret < 0) return false;
    avcodec_flush_buffers(codecCtx);
    {
        std::unique_lock<std::mutex> lock(compactLock);
        for (auto& buf : pcmBuffer) {
            if (buf) buf->reset();
        }
    }
    return true;
}

void FFMpegDecoder::playTo(IMixer *mixer) {
    int chCount = channelCount();
    if (chCount == 1) {
        mixer->setChannelUseDSP(true);
    } else if (chCount == 2) {
        mixer->setChannelUseDSP(false);
        mixer->postEvent(mkup<ChannelControl>(0, MIDIFile::CC::PAN, 0), 0);
        mixer->postEvent(mkup<ChannelControl>(1, MIDIFile::CC::PAN, 127), 0);
    }
    for (s_midichannel_id ch = 0; ch < chCount; ch++) {
        mixer->postEvent(mkup<ProgramChange>(ch, ch), 0);
    }
}
