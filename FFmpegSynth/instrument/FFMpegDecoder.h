#pragma once
#include <mutex>
#include <thread>

#include "interface/InstrumentProvider.h"
#include "io/InputStream.h"
#include "io/RandomAccessFile.h"
#include "util/MemoryFIFOBuffer.hpp"

extern "C" {
struct AVCodecContext;
struct AVIOContext;
struct AVFormatContext;
struct AVCodecParameters;
struct AVPacket;
struct AVFrame;
}

namespace yzrilyzr_simplesynth {
class IMixer;

ECLASS(FFMpegDecoder, public InstrumentProvider) {
   public:
    AVCodecContext* codecCtx = nullptr;
    u_sp<yzrilyzr_io::InputStream> inputStream;
    // 文件输入使用 RandomAccessFile，AVIO 通过它实现真正的定位；内存流输入则不支持 seek
    u_sp<yzrilyzr_io::RandomAccessFile> randomFile;
    AVIOContext* avioCtx = nullptr;
    AVFormatContext* formatCtx = nullptr;
    AVCodecParameters* codecParams = nullptr;
    uint8_t* ioBuffer = nullptr;
    AVPacket* packet;
    AVFrame* frame = nullptr;
    int audioStreamIndex = -1;
    u_sample_rate srcSampleRate;
    yzrilyzr_array::Array<u_sp<yzrilyzr_util::MemoryFIFOBuffer<u_sample>>> pcmBuffer;
    u_up<std::thread> worker;
    std::mutex compactLock;
    // 保护 av_read_frame / av_seek_frame 的串行化，避免解码线程与 seek 并发访问同一个 AVFormatContext
    std::mutex ioLock;
    int64_t streamSize = 0;
    bool workRunning;
    u_time duration = 0;
    // 构造函数和析构函数
    explicit FFMpegDecoder(u_sp<yzrilyzr_io::InputStream> ins);
    explicit FFMpegDecoder(u_sp<yzrilyzr_io::RandomAccessFile> raf);
    ~FFMpegDecoder() override;

    // 核心方法
    int requireData();

    // InstrumentProvider 接口实现
    NoteProcPtr get(s_bank_id bank, s_program_id program, u_sample_rate sampleRate) override;
    NoteProcPtr getDrumSet(s_bank_id bank, u_sample_rate sampleRate) override;

    // 工具方法
    int channelCount();
    void decodeThread();
    u_time getDuration();
    // 跳转到指定时间点（秒），成功返回 true。仅文件输入（RandomAccessFile）支持。
    bool seek(u_time seconds);
    void processAudioFrame(AVFrame * frame);

    void playTo(IMixer * mixer);

   private:
    void init();
};
}  // namespace yzrilyzr_simplesynth