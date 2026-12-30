#pragma once
#include <mutex>

#include "SimpleSynth.h"
#include "events/NoteData.hpp"
#include "interface/NoteProcessor.h"
#include "lua.hpp"
#include "yzrutil.h"

namespace yzrilyzr_simplesynth {
class Note;
class ChannelConfig;

EBCLASS(LuaNoteData) {
   public:
    lua_State* L = nullptr;
    bool luaInitialized = false;
    yzrilyzr_lang::String script = nullptr;

    // Lua函数引用
    int luaInitRef = LUA_NOREF;
    int luaGetAmpRef = LUA_NOREF;
    int luaPostProcessRef = LUA_NOREF;
    int luaNoMoreDataRef = LUA_NOREF;
    int luaNoteOnRef = LUA_NOREF;
    int luaNoteOffRef = LUA_NOREF;
    int luaCCRef = LUA_NOREF;
    LuaNoteData();
    ~LuaNoteData();

    void registerLuaAPI();
    void loadLuaScript();
};

ECLASS(LuaNoteProcessor, public NoteProcessor, NoteData<LuaNoteData>) {
   private:
    yzrilyzr_lang::String script_;
    LuaNoteData globalData;
    mutable std::mutex globalCopyLock;

   public:
    LuaNoteProcessor();
    LuaNoteProcessor(const yzrilyzr_lang::String& script);
    ~LuaNoteProcessor();

    void init(ChannelConfig & cfg) override;
    u_sample getAmp(const Note& note) const override;
    void postProcess(u_sample * input, u_index length) override;
    bool noMoreData(const Note& note) const override;
    void cc(ChannelConfig & cfg, ChannelControl & cc) override;
    void noteOn(ChannelConfig & cfg, s_note_id id, s_note_vel vel) override;
    void noteOff(ChannelConfig & cfg, s_note_id id, s_note_vel vel) override;
    NoteProcPtr clone() const override;

    void setScript(const yzrilyzr_lang::String& script);
    void onRegisterParam() override;
    LuaNoteData* init(LuaNoteData * data, const Note& note) const override;
};
}  // namespace yzrilyzr_simplesynth