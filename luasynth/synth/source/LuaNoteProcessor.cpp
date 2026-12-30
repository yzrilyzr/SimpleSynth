#include "LuaNoteProcessor.h"

#include "SimpleSynth.h"
#include "dsp/FastSin.h"
#include "dsp/RingBuffer.h"
#include "events/ChannelConfig.h"
#include "events/ChannelEvent.h"
#include "events/Note.h"
#include "lang/Exception.h"
#include "lang/System.h"
#include "util/ClassRegister.h"
#include "yzrutil.h"

using namespace yzrilyzr_lang;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_simplesynth;
// Lua绑定辅助方法实现
static void pushNoteToLua(const Note& note, lua_State* L) {
    lua_newtable(L);

    // 基本标识
    lua_pushnumber(L, note.uniqueID);
    lua_setfield(L, -2, "uniqueID");
    lua_pushnumber(L, note.id);
    lua_setfield(L, -2, "id");

    // 力度相关
    lua_pushnumber(L, note.velocitySynth);
    lua_setfield(L, -2, "velocitySynth");
    lua_pushnumber(L, note.velocity);
    lua_setfield(L, -2, "velocity");
    lua_pushnumber(L, note.velocityMapped);
    lua_setfield(L, -2, "velocityMapped");

    // 合成参数
    lua_pushnumber(L, note.phaseSynth);
    lua_setfield(L, -2, "phaseSynth");
    lua_pushnumber(L, note.freqSynth);
    lua_setfield(L, -2, "freqSynth");

    // 时间相关
    lua_pushnumber(L, note.startAtTime);
    lua_setfield(L, -2, "startAtTime");
    lua_pushnumber(L, note.passedTime);
    lua_setfield(L, -2, "passedTime");
    lua_pushnumber(L, note.closedAtTime);
    lua_setfield(L, -2, "closedAtTime");
    lua_pushnumber(L, note.closedPassedTime);
    lua_setfield(L, -2, "closedPassedTime");
    lua_pushnumber(L, note.forceCloseAtTime);
    lua_setfield(L, -2, "forceCloseAtTime");

    // 滑音 / 弯音
    lua_pushnumber(L, note.lastPortamentoID);
    lua_setfield(L, -2, "lastPortamentoID");
    lua_pushnumber(L, note.portamentoDeltaID);
    lua_setfield(L, -2, "portamentoDeltaID");
    //lua_pushnumber(L, note.idSynth);
    //lua_setfield(L, -2, "idSynth");
    lua_pushnumber(L, note.pitchBend);
    lua_setfield(L, -2, "pitchBend");

    // 状态标志
    lua_pushboolean(L, note.dataInvalidated);
    lua_setfield(L, -2, "dataInvalidated");
    lua_pushboolean(L, note.noMoreData);
    lua_setfield(L, -2, "noMoreData");

    // 注意：cfg 指针、lastNote 指针等复杂对象不暴露
}

static void pushChannelConfigToLua(ChannelConfig& cfg, lua_State* L) {
    lua_newtable(L);
    // 添加ChannelConfig属性到Lua表
    // 基础信息
    lua_pushnumber(L, cfg.sampleRate);
    lua_setfield(L, -2, "sampleRate");
    lua_pushnumber(L, cfg.currentTime);
    lua_setfield(L, -2, "currentTime");
    lua_pushnumber(L, cfg.deltaTime);
    lua_setfield(L, -2, "deltaTime");

    // 通道状态标志
    lua_pushboolean(L, cfg.Sustain);
    lua_setfield(L, -2, "Sustain");
    lua_pushboolean(L, cfg.MonoMode);
    lua_setfield(L, -2, "MonoMode");
    lua_pushboolean(L, cfg.Portamento);
    lua_setfield(L, -2, "Portamento");
    lua_pushboolean(L, cfg.Legato);
    lua_setfield(L, -2, "Legato");
    lua_pushboolean(L, cfg.Sostenuto);
    lua_setfield(L, -2, "Sostenuto");
    lua_pushboolean(L, cfg.SoftPedal);
    lua_setfield(L, -2, "SoftPedal");
    lua_pushboolean(L, cfg.IsDrumChannel);
    lua_setfield(L, -2, "IsDrumChannel");

    // 效果参数
    lua_pushnumber(L, cfg.PortamentoTime);
    lua_setfield(L, -2, "PortamentoTime");
    lua_pushnumber(L, cfg.Modulation);
    lua_setfield(L, -2, "Modulation");
    lua_pushnumber(L, cfg.ModRate);
    lua_setfield(L, -2, "ModRate");
    lua_pushnumber(L, cfg.ModDelay);
    lua_setfield(L, -2, "ModDelay");
    lua_pushnumber(L, cfg.ModDepth);
    lua_setfield(L, -2, "ModDepth");
    lua_pushnumber(L, cfg.Volume);
    lua_setfield(L, -2, "Volume");
    lua_pushnumber(L, cfg.Pan);
    lua_setfield(L, -2, "Pan");
    lua_pushnumber(L, cfg.ChannelPitchBend);
    lua_setfield(L, -2, "ChannelPitchBend");
    lua_pushnumber(L, cfg.PitchBendRange);
    lua_setfield(L, -2, "PitchBendRange");
    lua_pushnumber(L, cfg.Detune);
    lua_setfield(L, -2, "Detune");
    lua_pushnumber(L, cfg.Expression);
    lua_setfield(L, -2, "Expression");
    lua_pushnumber(L, cfg.Breath);
    lua_setfield(L, -2, "Breath");
    lua_pushnumber(L, cfg.Foot);
    lua_setfield(L, -2, "Foot");

    // 音高调整
    lua_pushnumber(L, cfg.FineTune);
    lua_setfield(L, -2, "FineTune");
    lua_pushnumber(L, cfg.CoarseTune);
    lua_setfield(L, -2, "CoarseTune");

    // 音色库与程序号
    lua_pushinteger(L, cfg.Bank);
    lua_setfield(L, -2, "Bank");
    lua_pushinteger(L, cfg.Program);
    lua_setfield(L, -2, "Program");
}

static void pushChannelControlToLua(ChannelControl& cc, lua_State* L) {
    lua_newtable(L);
    // 添加ChannelControl属性到Lua表
    lua_pushinteger(L, cc.channelID);
    lua_setfield(L, -2, "channelID");
    lua_pushinteger(L, cc.control);
    lua_setfield(L, -2, "control");
    lua_pushinteger(L, cc.value);
    lua_setfield(L, -2, "value");
}

static void copyGlobalVariables(lua_State* src, lua_State* dst) {
    // 遍历源状态的全局表
    lua_pushglobaltable(src);  // 压入 _G 表
    lua_pushnil(src);          // 第一个键
    while (lua_next(src, -2) != 0) {
        // 键在 -2，值在 -1
        const char* key = lua_tostring(src, -2);
        if (key && key[0] != '_') {  // 跳过内部变量（以下划线开头）
            if (strcmp(key, "Math") == 0) {
                lua_pop(src, 1);
                continue;
            }
            int type = lua_type(src, -1);
            if (type == LUA_TNUMBER) {
                lua_pushnumber(dst, lua_tonumber(src, -1));
                lua_setglobal(dst, key);
            } else if (type == LUA_TSTRING) {
                lua_pushstring(dst, lua_tostring(src, -1));
                lua_setglobal(dst, key);
            } else if (type == LUA_TTABLE) {
                // 仅复制一维数值表（假设索引连续，值为数字）
                // 如果需要更复杂的表，可以递归，但注意性能
                lua_newtable(dst);
                int len = 0;
                lua_pushnil(src);
                while (lua_next(src, -2) != 0) {
                    // 要求键是整数且值是数字
                    if (lua_type(src, -2) == LUA_TNUMBER && lua_type(src, -1) == LUA_TNUMBER) {
                        int idx = (int)lua_tonumber(src, -2);
                        lua_pushnumber(dst, lua_tonumber(src, -1));
                        lua_rawseti(dst, -2, idx);
                        if (idx > len) len = idx;
                    }
                    lua_pop(src, 1);
                }
                lua_setglobal(dst, key);
            }
            // 其他类型（函数、线程、用户数据等）忽略
        }
        lua_pop(src, 1);  // 弹出值，保留键用于下一次迭代
    }
    lua_pop(src, 1);  // 弹出 _G 表
}

LuaNoteProcessor::LuaNoteProcessor() {}
LuaNoteProcessor::LuaNoteProcessor(const String& script) : LuaNoteProcessor() { setScript(script); }

LuaNoteProcessor::~LuaNoteProcessor() {}
void LuaNoteProcessor::setScript(const yzrilyzr_lang::String& script) { this->script_ = script; }

void LuaNoteProcessor::onRegisterParam() { registerParamString("Script", &script_); }

void LuaNoteData::registerLuaAPI() {
    if (!L) return;
    // Math
    lua_newtable(L);
    // 注册常量
    lua_pushnumber(L, Math::PI);
    lua_setfield(L, -2, "PI");

    lua_pushnumber(L, Math::TAU);
    lua_setfield(L, -2, "TAU");

    lua_setglobal(L, "Math");

    // 注册工具函数
    lua_register(L, "fast_sin", [](lua_State* L) -> int {
        u_sample phase = luaL_checknumber(L, 1);
        u_sample freq = luaL_checknumber(L, 2);
        u_sample result = fast_sin(phase, freq);
        lua_pushnumber(L, result);
        return 1;
    });

    lua_register(L, "sin", [](lua_State* L) -> int {
        u_sample phase = luaL_checknumber(L, 1);
        u_sample result = Math::sin(phase);
        lua_pushnumber(L, result);
        return 1;
    });

    lua_register(L, "saw", [](lua_State* L) -> int {
        u_sample phase = luaL_checknumber(L, 1);
        u_sample result = (RingBufferUtil::mod1(phase) * 2.0 - 1.0);
        lua_pushnumber(L, result);
        return 1;
    });

    lua_register(L, "square", [](lua_State* L) -> int {
        u_sample phase = luaL_checknumber(L, 1);
        u_sample result = (RingBufferUtil::mod1(phase) > 0.5 ? 1.0 : -1.0);
        lua_pushnumber(L, result);
        return 1;
    });

    lua_register(L, "clamp", [](lua_State* L) -> int {
        u_sample x = luaL_checknumber(L, 1);
        u_sample minVal = luaL_optnumber(L, 2, -1.0);
        u_sample maxVal = luaL_optnumber(L, 3, 1.0);
        u_sample result = Math::max(minVal, Math::min(maxVal, x));
        lua_pushnumber(L, result);
        return 1;
    });

    lua_register(L, "print", [](lua_State* L) -> int {
        const char* x = luaL_checkstring(L, 1);
        System::out->println(String(x, UTF8));
        return 1;
    });
}

void LuaNoteData::loadLuaScript() {
    if (!L || script == nullptr) return;
    // 加载Lua脚本
    if (luaL_loadstring(L, script.c_str(UTF8)) != LUA_OK) {
        // 处理加载错误
        const char* err = lua_tostring(L, -1);
        System::err->println(String(err, UTF8));
        lua_pop(L, 1);
        return;
    }

    // 执行脚本
    if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
        const char* err = lua_tostring(L, -1);
        System::err->println(String(err, UTF8));
        lua_pop(L, 1);
        return;
    }

    // 获取Lua函数引用
    auto getFunctionRef = [this](const char* funcName) -> int {
        lua_getglobal(L, funcName);
        if (lua_isfunction(L, -1)) {
            return luaL_ref(L, LUA_REGISTRYINDEX);
        } else {
            lua_pop(L, 1);
            return LUA_NOREF;
        }
    };

    luaInitRef = getFunctionRef("init");
    luaGetAmpRef = getFunctionRef("getAmp");
    luaPostProcessRef = getFunctionRef("postProcess");
    luaNoMoreDataRef = getFunctionRef("noMoreData");
    luaNoteOnRef = getFunctionRef("noteOn");
    luaNoteOffRef = getFunctionRef("noteOff");
    luaCCRef = getFunctionRef("cc");

    luaInitialized = true;
}

void LuaNoteProcessor::init(ChannelConfig& cfg) {
    std::unique_lock<std::mutex> _lock(globalCopyLock);
    globalData.script = script_;
    globalData.loadLuaScript();
    if (!globalData.luaInitialized || globalData.luaInitRef == LUA_NOREF) {
        return;
    }
    lua_State* L = globalData.L;
    lua_rawgeti(L, LUA_REGISTRYINDEX, globalData.luaInitRef);
    pushChannelConfigToLua(cfg, L);
    if (lua_pcall(L, 1, 0, 0) != LUA_OK) {
        const char* err = lua_tostring(L, -1);
        System::err->println(String(err, UTF8));
        lua_pop(L, 1);
    }
}

u_sample LuaNoteProcessor::getAmp(const Note& note) const {
    LuaNoteData& data = *getData(note);
    if (!data.luaInitialized || data.luaGetAmpRef == LUA_NOREF) {
        return 0.0;
    }
    lua_State* L = data.L;
    lua_rawgeti(L, LUA_REGISTRYINDEX, data.luaGetAmpRef);
    pushNoteToLua(note, L);

    if (lua_pcall(L, 1, 1, 0) != LUA_OK) {
        const char* err = lua_tostring(L, -1);
        System::err->println(String(err, UTF8));
        lua_pop(L, 1);
        return 0.0;
    }

    u_sample result = lua_tonumber(L, -1);
    lua_pop(L, 1);
    return result;
}

void LuaNoteProcessor::postProcess(u_sample* input, u_index length) {
    std::unique_lock<std::mutex> _lock(globalCopyLock);
    if (!globalData.luaInitialized || globalData.luaPostProcessRef == LUA_NOREF) {
        return;
    }
    lua_State* L = globalData.L;
    lua_rawgeti(L, LUA_REGISTRYINDEX, globalData.luaPostProcessRef);
    lua_pushlightuserdata(L, input);  // 传递指针
    lua_pushinteger(L, length);       // 传递长度
    // 如果需要输出缓冲区，可以再加一个 lightuserdata
    if (lua_pcall(L, 2, 0, 0) != LUA_OK) {  // 2个参数，无返回值
        const char* err = lua_tostring(L, -1);
        System::err->println(String(err, UTF8));
        lua_pop(L, 1);
        return;
    }
}

bool LuaNoteProcessor::noMoreData(const Note& note) const {
    LuaNoteData& data = *getData(note);
    if (!data.luaInitialized || data.luaNoMoreDataRef == LUA_NOREF) {
        return note.closed(*note.cfg);
    }
    lua_State* L = data.L;
    lua_rawgeti(L, LUA_REGISTRYINDEX, data.luaNoMoreDataRef);
    pushNoteToLua(note, L);
    if (lua_pcall(L, 1, 1, 0) != LUA_OK) {
        const char* err = lua_tostring(L, -1);
        System::err->println(String(err, UTF8));
        lua_pop(L, 1);
        return note.closed(*note.cfg);
    }
    bool result = lua_toboolean(L, -1);
    lua_pop(L, 1);
    return result;
}

void LuaNoteProcessor::cc(ChannelConfig& cfg, ChannelControl& cc) {
    std::unique_lock<std::mutex> _lock(globalCopyLock);
    if (!globalData.luaInitialized || globalData.luaCCRef == LUA_NOREF) return;
    lua_State* L = globalData.L;
    lua_rawgeti(L, LUA_REGISTRYINDEX, globalData.luaCCRef);
    pushChannelConfigToLua(cfg, L);
    pushChannelControlToLua(cc, L);
    if (lua_pcall(L, 2, 0, 0) != LUA_OK) {
        const char* err = lua_tostring(L, -1);
        System::err->println(String(err, UTF8));
        lua_pop(L, 1);
    }
}

void LuaNoteProcessor::noteOn(ChannelConfig& cfg, s_note_id id, s_note_vel vel) {
    std::unique_lock<std::mutex> _lock(globalCopyLock);
    if (!globalData.luaInitialized || globalData.luaNoteOnRef == LUA_NOREF) return;
    lua_State* L = globalData.L;
    lua_rawgeti(L, LUA_REGISTRYINDEX, globalData.luaNoteOnRef);
    pushChannelConfigToLua(cfg, L);
    lua_pushinteger(L, id);
    lua_pushnumber(L, vel);
    if (lua_pcall(L, 3, 0, 0) != LUA_OK) {
        const char* err = lua_tostring(L, -1);
        System::err->println(String(err, UTF8));
        lua_pop(L, 1);
    }
}

void LuaNoteProcessor::noteOff(ChannelConfig& cfg, s_note_id id, s_note_vel vel) {
    std::unique_lock<std::mutex> _lock(globalCopyLock);
    if (!globalData.luaInitialized || globalData.luaNoteOffRef == LUA_NOREF) return;
    lua_State* L = globalData.L;
    lua_rawgeti(L, LUA_REGISTRYINDEX, globalData.luaNoteOffRef);
    pushChannelConfigToLua(cfg, L);
    lua_pushinteger(L, id);
    lua_pushnumber(L, vel);
    if (lua_pcall(L, 3, 0, 0) != LUA_OK) {
        const char* err = lua_tostring(L, -1);
        System::err->println(String(err, UTF8));
        lua_pop(L, 1);
    }
}

NoteProcPtr LuaNoteProcessor::clone() const { return mksp<LuaNoteProcessor>(script_); }

LuaNoteData::LuaNoteData() {
    L = luaL_newstate();
    if (!L) {
        throw RuntimeException("Lua State Exception");
    }
    // luaL_openlibs(L);
    registerLuaAPI();
}

LuaNoteData::~LuaNoteData() {
    if (L) {
        // 释放所有函数引用
        auto unref = [this](int& ref) {
            if (ref != LUA_NOREF) {
                luaL_unref(L, LUA_REGISTRYINDEX, ref);
                ref = LUA_NOREF;
            }
        };

        unref(luaInitRef);
        unref(luaGetAmpRef);
        unref(luaPostProcessRef);
        unref(luaNoMoreDataRef);
        unref(luaNoteOnRef);
        unref(luaNoteOffRef);
        unref(luaCCRef);

        lua_close(L);
        L = nullptr;
    }
    luaInitialized = false;
}

LuaNoteData* LuaNoteProcessor::init(LuaNoteData* data, const Note& note) const {
    if (data == nullptr) {
        data = new LuaNoteData();
    }
    if (data->script != script_) {
        data->script = script_;
        data->loadLuaScript();
    }
    if (globalData.luaInitialized && data->luaInitialized) {
        std::unique_lock<std::mutex> _lock(globalCopyLock);
        copyGlobalVariables(globalData.L, data->L);
    }
    return data;
}
