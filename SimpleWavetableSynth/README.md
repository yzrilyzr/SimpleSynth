# SimpleWavetableSynth (SWS)

一个基于 **SimpleSynth 合成框架** 和 **SimpleDSP DSP 模块** 构建的 SWS 波表合成器 VST3 插件。
所有源码/类名均以 `SWS` 前缀命名。

## 特性

- **波表引擎**：16 张工厂波表（Basic Shapes / Harmonic / Spectral / Formant / Vocal / Digital / Metallic / Strings / Brass / Pad / Bell / Pluck / Bass / Drive / Noise / Warm），每张 128 帧 × 1024 采样；帧间线性插值 + 帧内三次样条插值（使用 `yzrilyzr_dsp::InterpolateFunction`）。
- **双振荡器 A/B**：WT 选择、WT Pos、10 种 Warp 模式（Bend±/Sync/Triangle/PWM/FM/AM/ASync/Fold）、八度/半音/精调、1–16 复音 unison、Detune、Spread、Phase、随机相位、电平、声像、OSC B 同步。
- **噪声振荡器**：White / Pink / Brown。
- **双滤波器**：13 种模式（MG Low/High/Band 12/24、Notch、Formant、Comb、All Pass、Low/High Shelf），串行/并联路由，Drive、Keytrack、包络/LFO/力度调制。
- **包络**：2 组 AHDSR + 曲线 + 力度映射。
- **LFO**：2 组，6 种波形（Sine/Tri/Saw/Square/S&H/Env），Rate/Phase/Smooth/Delay/Trigger。
- **调制矩阵**：16 槽，16 种调制源 × 24 个目标。
- **效果链**：Hyper、Distortion、Flanger、Phaser、Chorus、Delay、Reverb、Compressor、3 段 EQ、Filter、主 Limiter。效果器使用 SimpleDSP 的 `Chorus`、`Phaser`、`Delayer`、`Freeverb`、`BiquadIIR`，动态处理为内联实现。
- **预设**：16 个工厂预设，VST 程序列表可选，支持状态保存/恢复。
- **UI**：VSTGUI `editor.uidesc`，深色波表合成器布局（顶部预设栏 + 左侧常驻 OSC A/B 区 + 中央大波形显示 + 8 个分页：OSC A / OSC B / FILTER / ENV / LFO / MATRIX / FX / GLOBAL），共 197 个自动化参数。
- **多语言**：英文 / 简体中文。自动跟随系统 UI 语言；GLOBAL 页的 `Language` 旋钮可手动切换（Auto / English / 中文），切换后 UI 文本与参数名/选项同步更新。也可用环境变量 `SWS_LANG=zh` 或 `SWS_LANG=en` 覆盖自动检测。

## 架构

```
SimpleWavetableSynth/
├── CMakeLists.txt
├── resource/
│   ├── editor.uidesc          # VSTGUI 界面（由 tools/generate.py 生成）
│   └── *_snapshot*.png
├── source/
│   ├── parameters.h/.cpp      # 参数表（生成）
│   ├── SWSPatch.h/.cpp        # 线程安全的共享参数状态 + 预设
│   ├── SWSWavetable.h/.cpp    # 波表库与插值
│   ├── SWSVoice.h/.cpp        # NoteProcessor 合成语音 + FX postProcess
│   ├── SWSInstrument.h/.cpp   # InstrumentProvider
│   ├── processor.h/.cpp       # VST3 Processor，驱动 Mixer
│   ├── controller.h/.cpp      # VST3 Controller，注册参数/程序/UI
│   ├── cids.h / version.h / entry.cpp
└── tools/generate.py          # 参数表 + UI 的唯一数据源
```

关键点：

- `SWSVoice` 继承 `NoteProcessor` 和 `NoteData<VoiceState>`，逐音符状态由框架的 `Note::uniqueID` 管理；相位、时间、力度来自 `NoteUpdater`。
- **复用 SimpleSynth 现成模块**：波表播放用框架的 `WaveSampler`（配合本插件的二维 morph `SampleProvider`，框架没有 2D morph），噪声用 `NoiseSrc`，包络用 `AHDSREnvelop`，DSP 效果用 SimpleDSP 的 `BiquadIIR` / `Chorus` / `Phaser` / `Delayer` / `Freeverb`。仅为框架缺失或低效的 Serum 特性（warp、调制矩阵、LFO、多模式滤波器）保留自定义代码。
- **性能**：所有 pow/exp/参数查找都在 `postProcess()` 中每 audio block 计算一次并写入 `RuntimeCache`；采样循环只做乘加与查表，`getAmp()` 内没有 `pow`。调制矩阵源/目标/深度在缓存中预解析。
- `SWSInstrument` 通过 `mixer->getGlobalConfig().setInstrumentProvider(...)` 安装；程序切换由 Processor 写入共享 `SWSPatch` 后发送 `ProgramChange`。
- 效果链在 `NoteProcessor::postProcess()` 中运行（对通道混合后的数据块处理）。

## 构建

已在 `SimpleSynth/CMakeLists.txt` 中加入：

```cmake
option(SIMPLESYNTH_WAVETABLE_VST "Build SimpleWavetableSynth (SWS) VST Plugin" ON)
```

正常构建整个 `libs_cpp` 工程即可；也可以只构建 `SimpleWavetableSynth` target。已用 MSVC x64 Release 验证：编译通过，Steinberg validator 47 项测试全部通过。

## 修改参数 / UI

`source/parameters.h/.cpp`、`source/localization.h/.cpp` 和 `resource/editor.uidesc` 均由 `tools/generate.py` 生成，翻译文本在 `tools/i18n_data.py`。修改参数列表或翻译后运行：

```
python tools/generate.py
```
