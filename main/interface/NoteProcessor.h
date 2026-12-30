#pragma once
#include "SimpleSynth.h"
#include "events/Note.h"
#include "util/ClassRegister.h"
#include "util/NodeVisitor.h"

namespace yzrilyzr_simplesynth {
class NoteProcessor;
class IMixer;
class IChannel;
class ChannelControl;
class PhaseSrc;
class Osc;
class ChannelConfig;
typedef u_sp<NoteProcessor> NoteProcPtr;
}  // namespace yzrilyzr_simplesynth
namespace yzrilyzr_dsp {
class DSP;
typedef u_sp<DSP> DSPPtr;
}  // namespace yzrilyzr_dsp
namespace yzrilyzr_array {
class SampleProvider;
}
namespace yzrilyzr_util {
namespace ParamType {
constexpr int NoteSrc = 2000;
constexpr int SampleData = 2001;
constexpr int PhaseSrc = 2002;
constexpr int OscSrc = 2003;
}  // namespace ParamType
namespace RegisterUtil {
U_EXPORT_API void registerParamPhaseSrc(yzrilyzr_util::ClassRegister& reg, const yzrilyzr_lang::String& name, u_sp<yzrilyzr_simplesynth::PhaseSrc>* value);
U_EXPORT_API void registerParamSrc(yzrilyzr_util::ClassRegister& reg, const yzrilyzr_lang::String& name, yzrilyzr_simplesynth::NoteProcPtr* value);
U_EXPORT_API void registerParamOscSrc(yzrilyzr_util::ClassRegister& reg, const yzrilyzr_lang::String& name, u_sp<yzrilyzr_simplesynth::Osc>* value);
U_EXPORT_API void registerParamDSP(yzrilyzr_util::ClassRegister& reg, const yzrilyzr_lang::String& name, yzrilyzr_dsp::DSPPtr* value);
U_EXPORT_API void registerParamSampleData(yzrilyzr_util::ClassRegister& reg, const yzrilyzr_lang::String& name, u_sp<yzrilyzr_array::SampleProvider>* value);
}  // namespace RegisterUtil
}  // namespace yzrilyzr_util

namespace yzrilyzr_simplesynth {
ECLASS(NoteProcessor, public yzrilyzr_util::ClassRegister) {
   public:
    virtual ~NoteProcessor() = default;
    virtual void init(ChannelConfig & cfg) {}                    // 初始化
    virtual inline u_sample getAmp(const Note& note) const = 0;  // 渲染每个音符（音符生命周期由合成器管理，无需手动初始化，在这里仅填写声音是如何产生的）
    virtual inline void getAmpBlock(const Note* noteSnapshots, u_sample* output, u_index length) {
        for (u_index i = 0; i < length; i++) {
            output[i] = getAmp(noteSnapshots[i]);
            // if(noMoreData(const_cast<Note&>(noteSnapshots[i])))break;
        }
    }
    // 给音符合并后的数据后处理（模拟箱体、混响、等等）
    virtual inline void postProcess(u_sample * input, u_index length) {}
    // 音符是否还有数据，供合成器管理生命周期
    virtual inline bool noMoreData(const Note& note) const { return note.closed(*note.cfg) || note.fclosed(*note.cfg); }

    virtual void cc(ChannelConfig & cfg, ChannelControl & cc) {}
    virtual void noteOn(ChannelConfig & cfg, s_note_id id, s_note_vel vel) {}   // 接收NoteOn事件
    virtual void noteOff(ChannelConfig & cfg, s_note_id id, s_note_vel vel) {}  // 接收NoteOff事件
    virtual NoteProcPtr clone() const = 0;
    yzrilyzr_lang::String toString() const override;
};
}  // namespace yzrilyzr_simplesynth
