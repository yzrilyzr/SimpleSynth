# -*- coding: utf-8 -*-
"""Translation data for SWS (zh-CN). English is the source language."""

# Longest-first matching against parameter names (CamelCase / with digits).
TOKEN_ZH = {
    "OscA": "振荡器A", "OscB": "振荡器B",
    "Filter1": "滤波器1", "Filter2": "滤波器2",
    "Env1": "包络1", "Env2": "包络2",
    "Lfo1": "LFO1", "Lfo2": "LFO2",
    "Fx10": "效果10", "Fx1": "效果1", "Fx2": "效果2", "Fx3": "效果3",
    "Fx4": "效果4", "Fx5": "效果5", "Fx6": "效果6", "Fx7": "效果7",
    "Fx8": "效果8", "Fx9": "效果9",
    "PitchBendRange": "弯音范围", "MasterTune": "主调音", "ModWheel": "调制轮",
    "Aftertouch": "触后", "VoiceLimit": "复音上限", "Expression": "表情",
    "Volume": "音量", "Pan": "声像", "GlideMode": "滑音模式", "Glide": "滑音",
    "Mono": "单音", "Sustain": "延音", "Limiter": "限幅器", "Macro": "宏",
    "Language": "语言", "FilterRoute": "滤波路由", "FilterMix": "滤波混合",
    "NoiseOn": "噪声开关", "NoiseType": "噪声类型", "NoiseLevel": "噪声电平",
    "WT": "波表", "WTPos": "波表位置", "WarpAmt": "变形量", "Warp": "变形",
    "Octave": "八度", "Semi": "半音", "Fine": "精调", "Unison": "复音数",
    "Detune": "失谐", "Spread": "声场扩展", "Phase": "相位", "RandPhase": "随机相位",
    "FixPitch": "固定音高", "Sync": "同步", "Level": "电平", "On": "开关",
    "Cutoff": "截止频率", "Reso": "共振", "Drive": "驱动", "Keytrack": "键位跟踪",
    "Env1Amt": "包络1量", "Env2Amt": "包络2量", "LFO1": "LFO1", "Vel": "力度",
    "Attack": "起音", "Hold": "保持", "Decay": "衰减", "SustainLvl": "延音",
    "Release": "释音", "ACurve": "起音曲线", "DCurve": "衰减曲线", "RCurve": "释音曲线",
    "VelAttack": "力度>起音", "VelLevel": "力度>电平", "Rate": "速率",
    "Shape": "波形", "Smooth": "平滑", "Delay": "延迟", "Trigger": "触发",
    "Src": "调制源", "Dst": "目标", "Amt": "量", "Amount": "量",
    "Hyper": "超空间", "Size": "尺寸", "Mix": "混合", "Dist": "失真",
    "Type": "类型", "Flanger": "镶边", "Feedback": "反馈", "Phaser": "相位器",
    "Stages": "级数", "Chorus": "合唱", "Time": "时间", "Reverb": "混响",
    "Damp": "阻尼", "Comp": "压缩", "Thresh": "阈值", "Ratio": "比率",
    "EQ": "均衡", "Low": "低频", "Mid": "中频", "High": "高频",
    "Filter": "滤波", "Resonance": "共振", "Bend": "弯曲", "Mode": "模式",
    "Note": "音符", "Pitch": "音高", "Amp": "音量", "Noise": "噪声",
    "Constant": "常量", "Velocity": "力度", "None": "无",
}

# Explicit overrides where token composition reads awkwardly.
PARAM_OVERRIDE_ZH = {
    "OscAWTPos": "振荡器A 波表位置", "OscBWTPos": "振荡器B 波表位置",
    "OscAWarp": "振荡器A 变形模式", "OscBWarp": "振荡器B 变形模式",
    "OscAWarpAmt": "振荡器A 变形量", "OscBWarpAmt": "振荡器B 变形量",
    "NoiseOn": "噪声开关", "NoiseType": "噪声类型", "NoiseLevel": "噪声电平",
    "FilterRoute": "滤波路由", "FilterMix": "滤波混合",
    "PitchBendRange": "弯音范围", "MasterTune": "主调音",
    "VoiceLimit": "复音上限", "ModWheel": "调制轮", "Aftertouch": "触后",
    "GlideMode": "滑音模式", "Language": "语言",
    "Fx1On": "超空间 开关", "Fx1Size": "超空间 尺寸", "Fx1Mix": "超空间 混合",
    "Fx8On": "压缩器 开关", "Fx8Threshold": "压缩器 阈值", "Fx8Ratio": "压缩器 比率",
    "Fx9On": "均衡器 开关", "Fx9Low": "均衡器 低频", "Fx9Mid": "均衡器 中频",
    "Fx9High": "均衡器 高频", "Fx10On": "滤波器 开关",
}

OPTION_ZH = {
    # wavetables
    "Basic Shapes": "基本波形", "Harmonic": "谐波", "Spectral": "频谱",
    "Formant": "共振峰", "Vocal": "人声", "Digital": "数字", "Metallic": "金属",
    "Strings": "弦乐", "Brass": "铜管", "Pad": "铺底", "Bell": "铃音",
    "Pluck": "弹拨", "Bass": "贝斯", "Drive": "驱动", "Noise": "噪声", "Warm": "温暖",
    # warp
    "Off": "关闭", "Bend+": "正向弯曲", "Bend-": "反向弯曲", "Sync": "同步",
    "Triangle": "三角波", "PWM": "脉宽调制", "FM": "调频", "AM": "调幅",
    "ASync": "异步", "Fold": "折叠",
    # LFO shapes / triggers
    "Sine": "正弦", "Saw": "锯齿", "Square": "方波", "Random": "随机保持",
    "Env": "包络", "Free": "自由", "Note": "音符触发",
    # filter types
    "MG Low 12": "MG 低通 12dB", "MG Low 24": "MG 低通 24dB",
    "MG High 12": "MG 高通 12dB", "MG High 24": "MG 高通 24dB",
    "MG Band 12": "MG 带通 12dB", "MG Band 24": "MG 带通 24dB",
    "Notch": "陷波", "Notch 24": "陷波 24dB", "Formant": "共振峰",
    "Comb": "梳状", "All Pass": "全通", "Low Shelf": "低频架", "High Shelf": "高频架",
    # other
    "Serial": "串联", "Parallel": "并联", "White": "白噪声", "Pink": "粉红噪声",
    "Brown": "棕噪声", "Always": "始终", "Legato": "连奏",
    "Hard": "硬削波", "Soft": "软削波", "Tape": "磁带", "Fold": "折叠",
    "Auto": "自动", "English": "英语", "中文": "中文",
    # modulation sources
    "Velocity": "力度", "Note": "音符", "Aftertouch": "触后",
    "Mod Wheel": "调制轮", "Pitch Bend": "弯音", "Macro 1": "宏 1",
    "Macro 2": "宏 2", "Macro 3": "宏 3", "Macro 4": "宏 4",
    "LFO 1": "LFO 1", "LFO 2": "LFO 2", "ENV 1": "包络 1", "ENV 2": "包络 2",
    "Noise": "噪声", "Constant": "常量",
    # modulation destinations
    "OSC A WT Pos": "振荡器A 波表位置", "OSC B WT Pos": "振荡器B 波表位置",
    "OSC A Pitch": "振荡器A 音高", "OSC B Pitch": "振荡器B 音高",
    "OSC A Level": "振荡器A 电平", "OSC B Level": "振荡器B 电平",
    "OSC A Warp": "振荡器A 变形", "OSC B Warp": "振荡器B 变形",
    "Filter 1 Cutoff": "滤波器1 截止", "Filter 1 Reso": "滤波器1 共振",
    "Filter 2 Cutoff": "滤波器2 截止", "Filter 2 Reso": "滤波器2 共振",
    "Filter Mix": "滤波混合", "Pitch": "音高", "Amp": "音量", "Pan": "声像",
    "LFO 1 Rate": "LFO1 速率", "LFO 2 Rate": "LFO2 速率",
    "ENV 1 Attack": "包络1 起音", "ENV 2 Attack": "包络2 起音",
    "Noise Level": "噪声电平", "Master Tune": "主调音", "Filter 1 Drive": "滤波器1 驱动",
}

PAGE_ZH = {
    "OSC A": "振荡器A", "OSC B": "振荡器B", "FILTER": "滤波器", "ENV": "包络",
    "LFO": "LFO", "MATRIX": "调制矩阵", "FX": "效果", "GLOBAL": "全局",
}

UI_ZH = {
    "SWS  /  WAVETABLE SYNTHESIZER": "SWS  /  波表合成器",
    "Built on SimpleSynth + SimpleDSP": "基于 SimpleSynth + SimpleDSP 构建",
    "PRESET": "预设",
    "OSC A": "振荡器 A", "OSC B": "振荡器 B",
    "WAVETABLE  /  OSC A": "波表 / 振荡器 A",
    "WAVETABLE  /  OSC B": "波表 / 振荡器 B",
    "PITCH / PHASE": "音高 / 相位",
    "WARP / UNISON / OUTPUT": "变形 / 复音 / 输出",
    "WAVETABLE MORPH": "波表变形",
    "SCAN  /  FRAME POSITION": "扫描 / 帧位置",
    "DRAG KNOBS  •  MOUSE WHEEL FOR FINE ADJUST": "拖动旋钮  •  滚轮微调",
    "FILTER 1": "滤波器 1", "FILTER 2": "滤波器 2", "FILTER RESPONSE": "滤波响应",
    "ROUTING / MIX": "路由 / 混合",
    "ENVELOPE 1": "包络 1", "ENVELOPE 2": "包络 2",
    "ENVELOPE 1 SHAPE": "包络 1 形状", "ENVELOPE 2 SHAPE": "包络 2 形状",
    "LFO 1": "LFO 1", "LFO 2": "LFO 2", "MACROS": "宏控制",
    "MODULATION SOURCES": "调制源",
    "MODULATION MATRIX  /  16 SLOTS": "调制矩阵 / 16 槽",
    "GLOBAL / PERFORMANCE": "全局 / 演奏",
    "SWS  WAVETABLE SYNTHESIZER": "SWS 波表合成器",
    "16 factory wavetables  •  2 oscillators + noise  •  2 multimode filters":
        "16 张工厂波表  •  2 个振荡器 + 噪声  •  2 个多模式滤波器",
    "2 envelopes  •  2 LFOs  •  16-slot modulation matrix  •  10 effects":
        "2 个包络  •  2 个 LFO  •  16 槽调制矩阵  •  10 个效果器",
    "Built with SimpleSynth framework modules and SimpleDSP DSP modules":
        "使用 SimpleSynth 框架模块与 SimpleDSP DSP 模块构建",
    "Use the preset menu above to load a factory patch": "使用上方预设菜单载入工厂音色",
    "ON": "开关", "ON ": "开关", "WARP": "变形", "LEVEL": "电平",
    "WT POS": "波表位置", "PHASE": "相位", "RAND": "随机", "SYNC": "同步",
    "TYPE": "类型",
    "HYPER": "超空间", "DISTORTION": "失真", "FLANGER": "镶边",
    "PHASER": "相位器", "CHORUS": "合唱", "DELAY": "延迟", "REVERB": "混响",
    "COMPRESSOR": "压缩器", "EQ": "均衡器", "FILTER": "滤波器",
    "01": "01", "02": "02", "03": "03", "04": "04", "05": "05",
    "06": "06", "07": "07", "08": "08", "09": "09", "10": "10",
}
