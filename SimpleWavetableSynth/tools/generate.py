# -*- coding: utf-8 -*-
"""
Single source of truth for SimpleWavetableSynth ("SWS-style" wavetable VST3).

Generates:
  ../source/parameters.h
  ../source/parameters.cpp
  ../resource/editor.uidesc

Run with:  python generate.py
"""
import os
import json
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import i18n_data as I18N

ROOT = os.path.dirname(HERE)
SRC = os.path.join(ROOT, "source")
RES = os.path.join(ROOT, "resource")

WT_NAMES = [
    "Basic Shapes", "Harmonic", "Spectral", "Formant", "Vocal", "Digital",
    "Metallic", "Strings", "Brass", "Pad", "Bell", "Pluck",
    "Bass", "Drive", "Noise", "Warm",
]
WARP_NAMES = ["Off", "Bend+", "Bend-", "Sync", "Triangle", "PWM", "FM", "AM", "ASync", "Fold"]
LFO_SHAPE_NAMES = ["Sine", "Triangle", "Saw", "Square", "Random", "Env"]
FILTER_TYPE_NAMES = [
    "MG Low 12", "MG Low 24", "MG High 12", "MG High 24", "MG Band 12",
    "MG Band 24", "Notch", "Notch 24", "Formant", "Comb", "All Pass",
    "Low Shelf", "High Shelf",
]
SOURCE_NAMES = [
    "None", "Velocity", "Note", "Aftertouch", "Mod Wheel", "Pitch Bend",
    "Macro 1", "Macro 2", "Macro 3", "Macro 4", "LFO 1", "LFO 2",
    "ENV 1", "ENV 2", "Noise", "Constant",
]
DEST_NAMES = [
    "None", "OSC A WT Pos", "OSC B WT Pos", "OSC A Pitch", "OSC B Pitch",
    "OSC A Level", "OSC B Level", "OSC A Warp", "OSC B Warp",
    "Filter 1 Cutoff", "Filter 1 Reso", "Filter 2 Cutoff", "Filter 2 Reso",
    "Filter Mix", "Pitch", "Amp", "Pan", "LFO 1 Rate", "LFO 2 Rate",
    "ENV 1 Attack", "ENV 2 Attack", "Noise Level", "Master Tune", "Filter 1 Drive",
]
FILTER_ROUTE_NAMES = ["Serial", "Parallel"]
NOISE_NAMES = ["White", "Pink", "Brown"]
PORTAMENTO_NAMES = ["Off", "Always", "Legato"]
LFO_TRIGGER_NAMES = ["Free", "Note", "Env"]
DIST_NAMES = ["Hard", "Soft", "Tape", "Fold"]

# (C++ name, UI title, default normalized, steps, options, page)
PARAMS = []

def P(name, title, default, page, steps=0, options=None):
    PARAMS.append((name, title, float(default), int(steps), options, page))

# --- Global -----------------------------------------------------------------
P("Volume", "Volume", 0.80, "GLOBAL")
P("Expression", "Expression", 1.00, "GLOBAL")
P("Pan", "Pan", 0.50, "GLOBAL")
P("PitchBendRange", "PB Range", 0.25, "GLOBAL")
P("MasterTune", "Master Tune", 0.50, "GLOBAL")
P("Glide", "Glide", 0.00, "GLOBAL")
P("GlideMode", "Glide Mode", 0.00, "GLOBAL", 0, PORTAMENTO_NAMES)
P("Mono", "Mono", 0.00, "GLOBAL", 1)
P("VoiceLimit", "Voices", 0.50, "GLOBAL")
P("Sustain", "Sustain", 0.00, "GLOBAL", 1)
P("Limiter", "Limiter", 1.00, "GLOBAL", 1)
P("Macro1", "Macro 1", 0.50, "GLOBAL")
P("Macro2", "Macro 2", 0.50, "GLOBAL")
P("Macro3", "Macro 3", 0.50, "GLOBAL")
P("Macro4", "Macro 4", 0.50, "GLOBAL")
P("ModWheel", "Mod Wheel", 0.00, "GLOBAL")
P("Aftertouch", "Aftertouch", 0.00, "GLOBAL")
LANGUAGE_NAMES = ["Auto", "English", "中文"]
P("Language", "Language", 0.00, "GLOBAL", 0, LANGUAGE_NAMES)

# --- Oscillator A ------------------------------------------------------------
for tag, title, default in [
    ("On", "On", 1.00), ("WT", "WT Select", 0.00), ("WTPos", "WT Pos", 0.00),
    ("Warp", "Warp", 0.00), ("WarpAmt", "Warp Amt", 0.50),
    ("Octave", "Octave", 0.50), ("Semi", "Semi", 0.50), ("Fine", "Fine", 0.50),
    ("Unison", "Unison", 0.00), ("Detune", "Detune", 0.10),
    ("Spread", "Spread", 0.30), ("Phase", "Phase", 0.00),
    ("RandPhase", "Rand Phase", 0.00), ("Level", "Level", 0.85),
    ("Pan", "Pan", 0.50),
]:
    opts = None
    steps = 0
    if tag == "WT":
        opts = WT_NAMES
    elif tag == "Warp":
        opts = WARP_NAMES
    elif tag == "RandPhase" or tag == "On":
        steps = 1
    P("OscA" + tag, "A " + title, default, "OSC A", steps, opts)

# --- Oscillator B ------------------------------------------------------------
for tag, title, default in [
    ("On", "On", 1.00), ("WT", "WT Select", 0.00), ("WTPos", "WT Pos", 0.35),
    ("Warp", "Warp", 0.00), ("WarpAmt", "Warp Amt", 0.50),
    ("Octave", "Octave", 0.50), ("Semi", "Semi", 0.50), ("Fine", "Fine", 0.50),
    ("Unison", "Unison", 0.00), ("Detune", "Detune", 0.10),
    ("Spread", "Spread", 0.30), ("Phase", "Phase", 0.00),
    ("RandPhase", "Rand Phase", 0.00), ("Level", "Level", 0.60),
    ("Pan", "Pan", 0.50), ("Sync", "Sync", 0.00), ("FixPitch", "Fix Pitch", 0.00),
]:
    opts = None
    steps = 0
    if tag == "WT":
        opts = WT_NAMES
    elif tag == "Warp":
        opts = WARP_NAMES
    elif tag in ("RandPhase", "On", "Sync", "FixPitch"):
        steps = 1
    P("OscB" + tag, "B " + title, default, "OSC B", steps, opts)

# --- Noise -------------------------------------------------------------------
P("NoiseOn", "Noise On", 0.00, "OSC B", 1)
P("NoiseType", "Noise Type", 0.00, "OSC B", 0, NOISE_NAMES)
P("NoiseLevel", "Noise Level", 0.30, "OSC B")

# --- Filters -----------------------------------------------------------------
P("FilterRoute", "Routing", 0.00, "FILTER", 0, FILTER_ROUTE_NAMES)
P("FilterMix", "Filter Mix", 0.50, "FILTER")
for n in (1, 2):
    pre = "Filter%d" % n
    for tag, title, default, steps, opts in [
        ("On", "On", 1.00 if n == 1 else 0.00, 1, None),
        ("Type", "Type", 0.00 if n == 1 else 1.00, 0, FILTER_TYPE_NAMES),
        ("Cutoff", "Cutoff", 0.60 if n == 1 else 0.50, 0, None),
        ("Reso", "Reso", 0.20, 0, None),
        ("Drive", "Drive", 0.10 if n == 1 else 0.00, 0, None),
        ("Keytrack", "Keytrack", 0.50, 0, None),
        ("Env1", "ENV 1", 0.50, 0, None),
        ("Env2", "ENV 2", 0.50, 0, None),
        ("LFO1", "LFO 1", 0.50, 0, None),
        ("Vel", "Velocity", 0.50, 0, None),
    ]:
        P(pre + tag, "F%d %s" % (n, title), default, "FILTER", steps, opts)

# --- Envelopes ---------------------------------------------------------------
for n in (1, 2):
    pre = "Env%d" % n
    for tag, title, default in [
        ("Attack", "Attack", 0.05 if n == 1 else 0.20),
        ("Hold", "Hold", 0.00),
        ("Decay", "Decay", 0.30 if n == 1 else 0.40),
        ("Sustain", "Sustain", 0.70 if n == 1 else 0.00),
        ("Release", "Release", 0.30 if n == 1 else 0.50),
        ("ACurve", "Attack Curve", 0.50),
        ("DCurve", "Decay Curve", 0.50),
        ("RCurve", "Release Curve", 0.50),
        ("VelAttack", "Vel > Attack", 0.00),
        ("VelLevel", "Vel > Level", 0.30),
    ]:
        P(pre + tag, "E%d %s" % (n, title), default, "ENV")

# --- LFOs --------------------------------------------------------------------
for n in (1, 2):
    pre = "Lfo%d" % n
    for tag, title, default, steps, opts in [
        ("Rate", "Rate", 0.30 if n == 1 else 0.40, 0, None),
        ("Shape", "Shape", 0.00 if n == 1 else 1.00, 0, LFO_SHAPE_NAMES),
        ("Phase", "Phase", 0.00, 0, None),
        ("Smooth", "Smooth", 0.20, 0, None),
        ("Delay", "Delay", 0.00, 0, None),
        ("Trigger", "Trigger", 0.00, 0, LFO_TRIGGER_NAMES),
    ]:
        P(pre + tag, "L%d %s" % (n, title), default, "LFO", steps, opts)

# --- Modulation matrix (16 slots) -------------------------------------------
for i in range(1, 17):
    P("Mod%dSrc" % i, "M%02d Source" % i, 0.00, "MATRIX", 0, SOURCE_NAMES)
    P("Mod%dAmt" % i, "M%02d Amount" % i, 0.50, "MATRIX")
    P("Mod%dDst" % i, "M%02d Dest" % i, 0.00, "MATRIX", 0, DEST_NAMES)

# --- FX ----------------------------------------------------------------------
FX_GROUPS = [
    ("Fx1On", "Hyper On", 0.00, 1, None), ("Fx1Size", "Hyper Size", 0.30, 0, None),
    ("Fx1Mix", "Hyper Mix", 0.30, 0, None),
    ("Fx2On", "Dist On", 0.00, 1, None), ("Fx2Drive", "Dist Drive", 0.30, 0, None),
    ("Fx2Type", "Dist Type", 0.00, 0, DIST_NAMES), ("Fx2Mix", "Dist Mix", 0.50, 0, None),
    ("Fx3On", "Flanger On", 0.00, 1, None), ("Fx3Rate", "Flanger Rate", 0.30, 0, None),
    ("Fx3Depth", "Flanger Depth", 0.40, 0, None), ("Fx3Feedback", "Flanger Feed", 0.30, 0, None),
    ("Fx3Mix", "Flanger Mix", 0.50, 0, None),
    ("Fx4On", "Phaser On", 0.00, 1, None), ("Fx4Rate", "Phaser Rate", 0.30, 0, None),
    ("Fx4Depth", "Phaser Depth", 0.40, 0, None), ("Fx4Feedback", "Phaser Feed", 0.30, 0, None),
    ("Fx4Stages", "Phaser Stages", 0.30, 0, None), ("Fx4Mix", "Phaser Mix", 0.50, 0, None),
    ("Fx5On", "Chorus On", 0.00, 1, None), ("Fx5Rate", "Chorus Rate", 0.30, 0, None),
    ("Fx5Depth", "Chorus Depth", 0.30, 0, None), ("Fx5Mix", "Chorus Mix", 0.50, 0, None),
    ("Fx6On", "Delay On", 0.00, 1, None), ("Fx6Time", "Delay Time", 0.35, 0, None),
    ("Fx6Feedback", "Delay Feed", 0.30, 0, None), ("Fx6Mix", "Delay Mix", 0.40, 0, None),
    ("Fx7On", "Reverb On", 0.00, 1, None), ("Fx7Size", "Reverb Size", 0.60, 0, None),
    ("Fx7Damp", "Reverb Damp", 0.30, 0, None), ("Fx7Mix", "Reverb Mix", 0.40, 0, None),
    ("Fx8On", "Comp On", 0.00, 1, None), ("Fx8Threshold", "Comp Thresh", 0.60, 0, None),
    ("Fx8Ratio", "Comp Ratio", 0.40, 0, None), ("Fx8Mix", "Comp Mix", 0.50, 0, None),
    ("Fx9On", "EQ On", 0.00, 1, None), ("Fx9Low", "EQ Low", 0.50, 0, None),
    ("Fx9Mid", "EQ Mid", 0.50, 0, None), ("Fx9High", "EQ High", 0.50, 0, None),
    ("Fx10On", "Filter On", 0.00, 1, None), ("Fx10Cutoff", "F Cutoff", 0.70, 0, None),
    ("Fx10Reso", "F Reso", 0.20, 0, None), ("Fx10Mix", "F Mix", 0.50, 0, None),
]
for name, title, default, steps, opts in FX_GROUPS:
    P(name, title, default, "FX", steps, opts)

PRESET_NAMES = [
    "Init", "Basic Saw", "Warm Pad", "Acid Lead", "Deep Bass", "Glass Bell",
    "Plucky Dip", "Fat Stack", "Digital Bell", "Formant Vox", "FM-ish Metal",
    "Sweeping Pad", "Hardstyle Lead", "Sub Bass", "Noise Sweep", "Detuned Choir",
]

PAGES = ["OSC A", "OSC B", "FILTER", "ENV", "LFO", "MATRIX", "FX", "GLOBAL"]


def cpp_string(s):
    # Emit UTF-8 bytes as a narrow string literal with hex escapes. The C++ side
    # converts these UTF-8 bytes to UTF-16 (TChar) before handing them to VSTGUI.
    b = s.encode("utf-8")
    return '"' + "".join(("\\%03o" % c) if c > 127 else chr(c) for c in b) + '"'


_TOKENS = sorted(I18N.TOKEN_ZH.keys(), key=len, reverse=True)


def zh_param(name):
    if name in I18N.PARAM_OVERRIDE_ZH:
        return I18N.PARAM_OVERRIDE_ZH[name]
    out, rest = [], name
    while rest:
        for tok in _TOKENS:
            if rest.startswith(tok):
                out.append(I18N.TOKEN_ZH[tok])
                rest = rest[len(tok):]
                break
        else:
            if rest[0].isdigit():
                out.append(rest[0])
                rest = rest[1:]
            else:
                # unknown segment: keep the original (CamelCase) text
                nxt = 1
                while nxt < len(rest) and (rest[nxt].islower() or rest[nxt].isdigit()):
                    nxt += 1
                out.append(rest[:nxt])
                rest = rest[nxt:]
    return " ".join(out)


def zh_option(text):
    return I18N.OPTION_ZH.get(text, text)


def zh_ui(text):
    return I18N.UI_ZH.get(text, text)


def gen_parameters():
    # collect unique option lists
    option_lists = []
    for name, title, default, steps, options, page in PARAMS:
        if options is not None and options not in option_lists:
            option_lists.append(options)
    arr_names = {}
    for i, opts in enumerate(option_lists):
        arr_names[tuple(opts)] = "kOptions_%d" % i

    lines = []
    lines.append("//------------------------------------------------------------------------")
    lines.append("// GENERATED FILE - do not edit. Run tools/generate.py to regenerate.")
    lines.append("//------------------------------------------------------------------------")
    lines.append("#pragma once")
    lines.append("")
    lines.append("#include <cstdint>")
    lines.append('#include "pluginterfaces/vst/vsttypes.h"')
    lines.append("")
    lines.append("namespace SWS {")
    lines.append("using Steinberg::Vst::ParamID;")
    lines.append("")
    lines.append("constexpr ParamID kParamProgram  = 900;")
    lines.append("constexpr ParamID kParamFirst    = 1000;")
    lines.append("")
    lines.append("enum SWSParam : ParamID {")
    for i, (name, *_rest) in enumerate(PARAMS):
        lines.append("    k%s = kParamFirst + %d," % (name, i))
    lines.append("    kParamCount = kParamFirst + %d" % len(PARAMS))
    lines.append("};")
    lines.append("")
    lines.append("struct ParamDef {")
    lines.append("    ParamID id;")
    lines.append("    const char* name;")
    lines.append("    float def;")
    lines.append("    int steps;")
    lines.append("    const char* const* items;")
    lines.append("    int itemCount;")
    lines.append("    const char* page;")
    lines.append("};")
    lines.append("")
    for opts in option_lists:
        lines.append("extern const char* const %s[];" % arr_names[tuple(opts)])
    lines.append("extern const ParamDef g_paramDefs[];")
    lines.append("extern const int g_paramCount;")
    lines.append("extern const char* const kPresetNames[];")
    lines.append("extern const int kPresetCount;")
    lines.append("extern const char* const kWavetableNames[];")
    lines.append("extern const int kWavetableCount;")
    lines.append("extern const char* const kPageNames[];")
    lines.append("extern const int kPageCount;")
    lines.append("inline int paramIndex(ParamID id) { return static_cast<int>(id) - static_cast<int>(kParamFirst); }")
    lines.append("}  // namespace SWS")
    with open(os.path.join(SRC, "parameters.h"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")

    # cpp
    lines = []
    lines.append("//------------------------------------------------------------------------")
    lines.append("// GENERATED FILE - do not edit. Run tools/generate.py to regenerate.")
    lines.append("//------------------------------------------------------------------------")
    lines.append('#include "parameters.h"')
    lines.append("")
    lines.append("namespace SWS {")
    for opts in option_lists:
        lines.append("const char* const %s[] = {" % arr_names[tuple(opts)])
        for o in opts:
            lines.append("    %s," % cpp_string(o))
        lines.append("};")
    lines.append("")
    lines.append("const ParamDef g_paramDefs[] = {")
    for name, title, default, steps, options, page in PARAMS:
        if options is None:
            arr, cnt = "nullptr", "0"
        else:
            arr, cnt = arr_names[tuple(options)], str(len(options))
        lines.append("    {%s, %s, %.6ff, %d, %s, %s, %s}," % (
            "k" + name, cpp_string(title), default, steps, arr, cnt, cpp_string(page)))
    lines.append("};")
    lines.append("const int g_paramCount = %d;" % len(PARAMS))
    lines.append("")
    lines.append("const char* const kPresetNames[] = {")
    for p in PRESET_NAMES:
        lines.append("    %s," % cpp_string(p))
    lines.append("};")
    lines.append("const int kPresetCount = %d;" % len(PRESET_NAMES))
    lines.append("")
    lines.append("const char* const kWavetableNames[] = {")
    for w in WT_NAMES:
        lines.append("    %s," % cpp_string(w))
    lines.append("};")
    lines.append("const int kWavetableCount = %d;" % len(WT_NAMES))
    lines.append("")
    lines.append("const char* const kPageNames[] = {")
    for p in PAGES:
        lines.append("    %s," % cpp_string(p))
    lines.append("};")
    lines.append("const int kPageCount = %d;" % len(PAGES))
    lines.append("}  // namespace SWS")
    with open(os.path.join(SRC, "parameters.cpp"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")


def gen_localization():
    option_lists = []
    for name, title, default, steps, options, page in PARAMS:
        if options is not None and options not in option_lists:
            option_lists.append(options)
    arr_names = {}
    for i, opts in enumerate(option_lists):
        arr_names[tuple(opts)] = "kOptions_%d" % i

    h = []
    h.append("//------------------------------------------------------------------------")
    h.append("// GENERATED FILE - do not edit. Run tools/generate.py to regenerate.")
    h.append("//------------------------------------------------------------------------")
    h.append("#pragma once")
    h.append('#include "parameters.h"')
    h.append("")
    h.append("namespace SWS {")
    h.append("enum class Lang { EN = 0, ZH = 1 };")
    h.append("Lang detectLang();")
    h.append("const ParamDef* paramDefs(Lang lang);")
    h.append("const char* const* presetNames(Lang lang);")
    h.append("const char* const* pageNames(Lang lang);")
    h.append("}  // namespace SWS")
    with open(os.path.join(SRC, "localization.h"), "w", encoding="utf-8") as f:
        f.write("\n".join(h) + "\n")

    c = []
    c.append("//------------------------------------------------------------------------")
    c.append("// GENERATED FILE - do not edit. Run tools/generate.py to regenerate.")
    c.append("//------------------------------------------------------------------------")
    c.append('#include "localization.h"')
    c.append("#include <cctype>")
    c.append("#include <cstdlib>")
    c.append("#include <cstring>")
    c.append("#ifdef _WIN32")
    c.append("#include <windows.h>")
    c.append("#endif")
    c.append("")
    c.append("namespace SWS {")
    c.append("namespace {")
    for opts in option_lists:
        c.append("const char* const %s_zh[] = {" % arr_names[tuple(opts)])
        for o in opts:
            c.append("    %s," % cpp_string(zh_option(o)))
        c.append("};")
    c.append("")
    c.append("const ParamDef g_paramDefsZh[] = {")
    for name, title, default, steps, options, page in PARAMS:
        if options is None:
            arr, cnt = "nullptr", "0"
        else:
            arr, cnt = arr_names[tuple(options)] + "_zh", str(len(options))
        c.append("    {%s, %s, %.6ff, %d, %s, %s, %s}," % (
            "k" + name, cpp_string(zh_param(name)), default, steps,
            arr, cnt, cpp_string(zh_ui(page))))
    c.append("};")
    c.append("")
    c.append("const char* const kPresetNamesZh[] = {")
    for p in PRESET_NAMES:
        c.append("    %s," % cpp_string(p))
    c.append("};")
    c.append("const char* const kPageNamesZh[] = {")
    for p in PAGES:
        c.append("    %s," % cpp_string(I18N.PAGE_ZH.get(p, p)))
    c.append("};")
    c.append("")
    c.append("bool ieq(const char* a, const char* b) {")
    c.append("    while (*a && *b) {")
    c.append("        if (std::tolower(static_cast<unsigned char>(*a)) !=")
    c.append("            std::tolower(static_cast<unsigned char>(*b))) return false;")
    c.append("        ++a; ++b;")
    c.append("    }")
    c.append("    return *a == 0 && *b == 0;")
    c.append("}")
    c.append("}  // namespace")
    c.append("")
    c.append("Lang detectLang() {")
    c.append('    const char* env = std::getenv("SWS_LANG");')
    c.append("    if (env) {")
    c.append('        if (ieq(env, "zh") || ieq(env, "zh-cn") || ieq(env, "zh_CN")) return Lang::ZH;')
    c.append('        if (ieq(env, "en") || ieq(env, "en-us")) return Lang::EN;')
    c.append("    }")
    c.append("#ifdef _WIN32")
    c.append("    LANGID id = GetUserDefaultUILanguage();")
    c.append("    if (PRIMARYLANGID(id) == LANG_CHINESE) return Lang::ZH;")
    c.append("#endif")
    c.append("    return Lang::EN;")
    c.append("}")
    c.append("")
    c.append("const ParamDef* paramDefs(Lang lang) {")
    c.append("    return lang == Lang::ZH ? g_paramDefsZh : g_paramDefs;")
    c.append("}")
    c.append("const char* const* presetNames(Lang lang) {")
    c.append("    return lang == Lang::ZH ? kPresetNamesZh : kPresetNames;")
    c.append("}")
    c.append("const char* const* pageNames(Lang lang) {")
    c.append("    return lang == Lang::ZH ? kPageNamesZh : kPageNames;")
    c.append("}")
    c.append("}  // namespace SWS")
    with open(os.path.join(SRC, "localization.cpp"), "w", encoding="utf-8") as f:
        f.write("\n".join(c) + "\n")


# --- VSTGUI uidesc generation -------------------------------------------------
# Wavetable-synth layout: top preset bar, always-visible OSC rail on the left,
# and a tabbed main area with dark "display" panels and neon accents.

_UID = {"n": 0}


def uniq(prefix="v"):
    _UID["n"] += 1
    return "%s%d" % (prefix, _UID["n"])


def knob(name, x, y, size=40):
    return {
        "attributes": {
            "angle-range": "270",
            "angle-start": "135",
            "class": "CKnob",
            "control-tag": "p_" + name,
            "corona-color": "Accent",
            "corona-dash-dot": "false",
            "corona-drawing": "true",
            "corona-inset": "8",
            "corona-line-cap-butt": "true",
            "corona-outline": "true",
            "corona-outline-width-add": "2",
            "handle-color": "White",
            "handle-line-width": "6",
            "handle-shadow-color": "Display",
            "knob-range": "200",
            "mouse-enabled": "true",
            "opacity": "1",
            "origin": "%d, %d" % (x, y),
            "size": "%d, %d" % (size, size),
            "skip-handle-drawing": "true",
            "transparent": "false",
            "value-inset": "3",
            "wants-focus": "true",
            "wheel-inc-value": "0.01",
            "zoom-factor": "1.5",
        }
    }


_UI_LANG = "en"
TITLE_BY_NAME = {p[0]: p[1] for p in PARAMS}


def label(text, x, y, w=90, h=14, color="Text", font="Small", tag=None, align="center"):
    if _UI_LANG == "zh":
        text = zh_ui(text)
    a = {
        "class": "CTextLabel",
        "font": font,
        "font-antialias": "true",
        "font-color": color,
        "mouse-enabled": "false",
        "opacity": "1",
        "origin": "%d, %d" % (x, y),
        "size": "%d, %d" % (w, h),
        "text-alignment": align,
        "title": text,
        "transparent": "true",
        "wants-focus": "false",
    }
    if tag is not None:
        a["control-tag"] = tag
        a["mouse-enabled"] = "true"
        a["wants-focus"] = "true"
        a["wheel-inc-value"] = "0.01"
    return {"attributes": a}


def optionmenu(tag, x, y, w=130, h=20, font="Small"):
    return {
        "attributes": {
            "back-color": "Panel 2",
            "class": "COptionMenu",
            "control-tag": tag,
            "font": font,
            "font-antialias": "true",
            "font-color": "Text",
            "frame-color": "Accent",
            "frame-width": "1",
            "menu-check-style": "false",
            "menu-popup-style": "true",
            "mouse-enabled": "true",
            "opacity": "1",
            "origin": "%d, %d" % (x, y),
            "size": "%d, %d" % (w, h),
            "style-round-rect": "true",
            "text-alignment": "center",
            "transparent": "false",
            "wants-focus": "true",
            "wheel-inc-value": "0.01",
        }
    }


def paramdisplay(name, x, y, w=200, h=24, color="Accent", font="Normal", align="left"):
    return {
        "attributes": {
            "back-color": "Display",
            "class": "CParamDisplay",
            "control-tag": "p_" + name,
            "font": font,
            "font-antialias": "true",
            "font-color": color,
            "frame-color": "Panel 2",
            "frame-width": "0",
            "mouse-enabled": "false",
            "opacity": "1",
            "origin": "%d, %d" % (x, y),
            "size": "%d, %d" % (w, h),
            "text-alignment": align,
            "transparent": "true",
            "value-precision": "3",
            "wants-focus": "false",
            "wheel-inc-value": "0.01",
        }
    }


def hslider(name, x, y, w=300, h=18):
    return {
        "attributes": {
            "back-color": "Panel 2",
            "class": "CSlider",
            "control-tag": "p_" + name,
            "handle-color": "Accent",
            "frame-color": "Accent",
            "frame-width": "1",
            "mouse-enabled": "true",
            "opacity": "1",
            "origin": "%d, %d" % (x, y),
            "size": "%d, %d" % (w, h),
            "slider-mode": "horizontal",
            "transparent": "false",
            "wants-focus": "true",
            "wheel-inc-value": "0.01",
        }
    }


def box(x, y, w, h, bg="Panel"):
    return {
        "attributes": {
            "background-color": bg,
            "background-color-draw-style": "filled and stroked",
            "class": "CViewContainer",
            "mouse-enabled": "false",
            "opacity": "1",
            "origin": "%d, %d" % (x, y),
            "size": "%d, %d" % (w, h),
            "transparent": "false",
            "wants-focus": "false",
        }
    }


def put_knob(children, name, x, y, cap=None, size=40):
    children["k_" + name] = knob(name, x, y, size)
    if cap is None:
        cap = zh_param(name) if _UI_LANG == "zh" else TITLE_BY_NAME.get(name, name)
        if _UI_LANG == "zh":
            cap = zh_ui(cap)  # in case the title is also a UI key
    children["l_" + name] = label(cap, x - 12, y + size + 2, size + 24, 13, "Muted")


def put_menu(children, name, x, y, w=130):
    children["o_" + name] = optionmenu("p_" + name, x, y, w)
    children["l_" + name + "_t"] = label(name, x, y - 14, w, 13, "Muted")


def params_by_page(page):
    return [p for p in PARAMS if p[5] == page]


def add_grid(children, names, x, y, cols=4, dx=96, dy=68, caps=None, size=40):
    for i, name in enumerate(names):
        cx = x + (i % cols) * dx
        cy = y + (i // cols) * dy
        cap = caps[i] if caps and i < len(caps) else None
        put_knob(children, name, cx, cy, cap, size)


def build_doc(lang):
    global _UI_LANG
    _UI_LANG = lang
    suffix = "_zh" if lang == "zh" else "_en"
    control_tags = {}
    for name, title, default, steps, options, page in PARAMS:
        control_tags["p_" + name] = str(k_param_id(name))
    control_tags["pageswitch"] = "999"
    control_tags["program"] = str(kParamProgramConst)

    templates = {}
    children = {}

    # ---------------- Header ----------------
    children["title"] = label("SWS  /  WAVETABLE SYNTHESIZER", 16, 8, 460, 24,
                              "Accent", "Title", align="left")
    children["subtitle"] = label("Built on SimpleSynth + SimpleDSP", 18, 34, 340, 14,
                                 "Muted", "Small", align="left")
    children["preset_lbl"] = label("PRESET", 474, 20, 54, 16, "Muted")
    children["program"] = optionmenu("program", 530, 14, 268, 26, "Normal")
    for nm, xx in [("Volume", 824), ("Pan", 880), ("Expression", 936),
                   ("Limiter", 992), ("MasterTune", 1048)]:
        put_knob(children, nm, xx, 8, None, 40)

    children["header_bg"] = box(0, 0, 1120, 64, "Panel 2")
    # background goes last so it is drawn behind? VSTGUI draws in insertion order,
    # so move it to the front by rebuilding the dict order.
    children = {"header_bg": children.pop("header_bg"), **children}

    # ---------------- Left OSC rail ----------------
    rail_children = {}
    for is_b, oy in [(False, 0), (True, 322)]:
        tag = "B" if is_b else "A"
        p = lambda s: "Osc" + tag + s
        gx, gy, gw, gh = 0, oy, 250, 318
        g = {}
        g["bg"] = box(gx, gy, gw, gh, "Panel")
        g["title"] = label("OSC " + tag, gx + 10, gy + 6, 120, 18, "Accent", "Normal", align="left")
        g["wtmenu"] = optionmenu("p_" + p("WT"), gx + 8, gy + 28, 158, 22)
        put_knob(g, p("On"), gx + 196, gy + 26, "ON", 38)
        put_knob(g, p("WTPos"), gx + 18, gy + 76, "WT POS", 44)
        put_knob(g, p("WarpAmt"), gx + 102, gy + 76, "WARP", 44)
        put_knob(g, p("Level"), gx + 186, gy + 76, "LEVEL", 44)
        add_grid(g, [p("Octave"), p("Semi"), p("Fine")], gx + 18, gy + 146, 3, 84, 64, size=38)
        add_grid(g, [p("Unison"), p("Detune"), p("Spread")], gx + 18, gy + 214, 3, 84, 64, size=38)
        g["warpmenu"] = optionmenu("p_" + p("Warp"), gx + 8, gy + 288, 140, 20)
        put_knob(g, p("Phase"), gx + 158, gy + 276, "PHASE", 36)
        if is_b:
            put_knob(g, p("Sync"), gx + 204, gy + 276, "SYNC", 36)
        else:
            put_knob(g, p("RandPhase"), gx + 204, gy + 276, "RAND", 36)
        for k, v in g.items():
            rail_children[("osc%s_" % tag) + k] = v

    # Noise mini section in the remaining rail strip
    rail_children["noise_bg"] = box(0, 642, 250, 0, "Panel")  # no space; noise lives on OSC B page

    children["rail"] = {
        "attributes": {
            "background-color": "Panel 2",
            "background-color-draw-style": "filled and stroked",
            "class": "CViewContainer",
            "mouse-enabled": "true",
            "opacity": "1",
            "origin": "8, 72",
            "size": "250, 640",
            "transparent": "false",
            "wants-focus": "false",
        },
        "children": rail_children,
    }

    # ---------------- Main tabbed area ----------------
    children["pageswitch"] = {
        "attributes": {
            "class": "CSegmentButton",
            "control-tag": "pageswitch",
            "default-value": "0.5",
            "font": "Small",
            "font-antialias": "true",
            "frame-color": "Accent",
            "frame-width": "1",
            "max-value": "7",
            "min-value": "0",
            "mouse-enabled": "true",
            "opacity": "1",
            "origin": "0, 0",
            "round-radius": "4",
            "segment-names": ",".join(I18N.PAGE_ZH.get(p, p) if lang == "zh" else p for p in PAGES),
            "selection-mode": "Single",
            "size": "846, 28",
            "style": "horizontal",
            "text-alignment": "center",
            "text-color": "Muted",
            "text-color-highlighted": "White",
            "transparent": "false",
            "wants-focus": "true",
            "wheel-inc-value": "0.1",
        }
    }
    children["pages"] = {
        "attributes": {
            "animation-style": "fade",
            "animation-time": "0",
            "class": "UIViewSwitchContainer",
            "mouse-enabled": "true",
            "opacity": "1",
            "origin": "0, 34",
            "size": "846, 606",
            "template-names": ",".join("page" + suffix + "_" + p.replace(" ", "_") for p in PAGES),
            "template-switch-control": "pageswitch",
            "transparent": "true",
            "wants-focus": "false",
        }
    }
    children["main"] = {
        "attributes": {
            "background-color": "Background",
            "background-color-draw-style": "filled and stroked",
            "class": "CViewContainer",
            "mouse-enabled": "true",
            "opacity": "1",
            "origin": "266, 72",
            "size": "846, 640",
            "transparent": "false",
            "wants-focus": "false",
        },
        "children": {
            "pageswitch": children.pop("pageswitch"),
            "pages": children.pop("pages"),
        },
    }

    templates["view" + suffix] = {
        "attributes": {
            "background-color": "Background",
            "background-color-draw-style": "filled and stroked",
            "class": "CViewContainer",
            "mouse-enabled": "true",
            "opacity": "1",
            "origin": "0, 0",
            "size": "1120, 720",
            "transparent": "false",
            "wants-focus": "false",
        },
        "children": children,
    }

    # ---------------- Page templates ----------------
    for page in PAGES:
        pc = {}
        tname = "page" + suffix + "_" + page.replace(" ", "_")
        if page in ("OSC A", "OSC B"):
            is_b = page == "OSC B"
            p = lambda s: "Osc" + ("B" if is_b else "A") + s
            pc["display"] = box(8, 8, 410, 132, "Display")
            pc["disp_title"] = label("WAVETABLE  /  " + page, 20, 16, 380, 18, "Accent", "Normal", align="left")
            pc["disp_name"] = paramdisplay(p("WT"), 20, 42, 380, 30, "Accent", "Title")
            pc["disp_pos"] = paramdisplay(p("WTPos"), 20, 84, 380, 26, "Text", "Normal")
            pc["pitch_bg"] = box(8, 148, 410, 196, "Panel")
            pc["pitch_title"] = label("PITCH / PHASE", 18, 154, 200, 16, "Accent", "Normal", align="left")
            add_grid(pc, [p("Octave"), p("Semi"), p("Fine"), p("Phase")],
                     20, 180, 4, 96, 70, size=42)
            add_grid(pc, [p("RandPhase")] + ([p("Sync"), p("FixPitch")] if is_b else []),
                     20, 254, 3, 96, 70, size=42)
            pc["uni_bg"] = box(8, 352, 410, 246, "Panel")
            pc["uni_title"] = label("WARP / UNISON / OUTPUT", 18, 358, 300, 16, "Accent", "Normal", align="left")
            pc["warp_menu"] = optionmenu("p_" + p("Warp"), 18, 384, 160, 22)
            add_grid(pc, [p("WarpAmt"), p("Unison"), p("Detune"), p("Spread")],
                     18, 418, 4, 96, 70, size=42)
            add_grid(pc, [p("Level"), p("Pan"), p("On")], 18, 492, 3, 96, 70, size=42)
            if is_b:
                add_grid(pc, ["NoiseOn", "NoiseType", "NoiseLevel"], 18, 562, 3, 96, 44, size=30)
            pc["big_display"] = box(428, 8, 410, 480, "Display")
            pc["big_label"] = label("WAVETABLE MORPH", 440, 18, 380, 20, "Muted", "Normal")
            pc["scan_label"] = label("SCAN  /  FRAME POSITION", 440, 450, 380, 16, "Muted")
            pc["pos_slider"] = hslider(p("WTPos"), 440, 472, 386, 20)
            pc["legend"] = label("DRAG KNOBS  •  MOUSE WHEEL FOR FINE ADJUST", 428, 500, 410, 16, "Muted")
        elif page == "FILTER":
            for idx, fx in enumerate([0, 1]):
                bx = 8 + idx * 418
                pre = "Filter%d" % (idx + 1)
                pc["bg%d" % idx] = box(bx, 8, 410, 420, "Panel")
                pc["title%d" % idx] = label("FILTER %d" % (idx + 1), bx + 14, 14, 200, 18, "Accent", "Normal", align="left")
                pc["typ%d" % idx] = optionmenu("p_" + pre + "Type", bx + 14, 40, 250, 22)
                pc["disp%d" % idx] = paramdisplay(pre + "Cutoff", bx + 14, 70, 300, 26, "Accent", "Normal")
                names = [pre + s for s in ("On", "Cutoff", "Reso", "Drive", "Keytrack",
                                           "Env1", "Env2", "LFO1", "Vel")]
                add_grid(pc, names, bx + 14, 108, 3, 128, 72, size=44)
            pc["route_bg"] = box(8, 436, 828, 162, "Panel")
            pc["route_title"] = label("ROUTING / MIX", 20, 442, 300, 16, "Accent", "Normal", align="left")
            pc["route_menu"] = optionmenu("p_FilterRoute", 20, 466, 180, 24)
            add_grid(pc, ["FilterMix"], 220, 462, 1, 100, 70, size=48)
            pc["resp"] = box(360, 462, 460, 120, "Display")
            pc["resp_label"] = label("FILTER RESPONSE", 372, 470, 420, 18, "Muted")

        elif page == "ENV":
            for idx in (0, 1):
                bx = 8 + idx * 418
                pre = "Env%d" % (idx + 1)
                pc["bg%d" % idx] = box(bx, 8, 410, 330, "Panel")
                pc["title%d" % idx] = label("ENVELOPE %d" % (idx + 1), bx + 14, 14, 220, 18, "Accent", "Normal", align="left")
                names = [pre + s for s in ("Attack", "Hold", "Decay", "Sustain", "Release",
                                           "ACurve", "DCurve", "RCurve", "VelAttack", "VelLevel")]
                add_grid(pc, names, bx + 14, 46, 5, 78, 72, size=42)
            for idx in (0, 1):
                bx = 8 + idx * 418
                pc["graph%d" % idx] = box(bx, 346, 410, 252, "Display")
                pc["glabel%d" % idx] = label("ENVELOPE %d SHAPE" % (idx + 1), bx + 14, 354, 300, 18, "Muted")

        elif page == "LFO":
            for idx in (0, 1):
                bx = 8 + idx * 418
                pre = "Lfo%d" % (idx + 1)
                pc["bg%d" % idx] = box(bx, 8, 410, 300, "Panel")
                pc["title%d" % idx] = label("LFO %d" % (idx + 1), bx + 14, 14, 220, 18, "Accent", "Normal", align="left")
                pc["shape%d" % idx] = optionmenu("p_" + pre + "Shape", bx + 14, 40, 180, 22)
                pc["trig%d" % idx] = optionmenu("p_" + pre + "Trigger", bx + 204, 40, 180, 22)
                add_grid(pc, [pre + s for s in ("Rate", "Phase", "Smooth", "Delay")],
                         bx + 14, 78, 4, 96, 72, size=44)
            pc["macro_bg"] = box(8, 318, 828, 180, "Panel")
            pc["macro_title"] = label("MACROS", 20, 324, 220, 18, "Accent", "Normal", align="left")
            add_grid(pc, ["Macro1", "Macro2", "Macro3", "Macro4"], 30, 356, 4, 190, 90, size=56)
            pc["lfo_graph"] = box(8, 506, 828, 92, "Display")
            pc["lfo_glabel"] = label("MODULATION SOURCES", 20, 514, 300, 18, "Muted")

        elif page == "MATRIX":
            pc["title"] = label("MODULATION MATRIX  /  16 SLOTS", 12, 6, 500, 18, "Accent", "Normal", align="left")
            for i in range(16):
                col = i // 8
                row = i % 8
                bx = 8 + col * 418
                y = 34 + row * 70
                n = i + 1
                pc["bgm%d" % n] = box(bx, y, 410, 62, "Panel")
                pc["src%d" % n] = optionmenu("p_Mod%dSrc" % n, bx + 8, y + 8, 150, 22)
                pc["amt%d" % n] = knob("Mod%dAmt" % n, bx + 172, y + 8, 42)
                pc["dst%d" % n] = optionmenu("p_Mod%dDst" % n, bx + 228, y + 8, 174, 22)
                pc["num%d" % n] = label("%02d" % n, bx + 2, y + 20, 14, 14, "Muted")

        elif page == "FX":
            groups = [
                ("Fx1", "HYPER", ["Fx1On", "Fx1Size", "Fx1Mix"]),
                ("Fx2", "DISTORTION", ["Fx2On", "Fx2Drive", "Fx2Type", "Fx2Mix"]),
                ("Fx3", "FLANGER", ["Fx3On", "Fx3Rate", "Fx3Depth", "Fx3Feedback", "Fx3Mix"]),
                ("Fx4", "PHASER", ["Fx4On", "Fx4Rate", "Fx4Depth", "Fx4Feedback", "Fx4Stages", "Fx4Mix"]),
                ("Fx5", "CHORUS", ["Fx5On", "Fx5Rate", "Fx5Depth", "Fx5Mix"]),
                ("Fx6", "DELAY", ["Fx6On", "Fx6Time", "Fx6Feedback", "Fx6Mix"]),
                ("Fx7", "REVERB", ["Fx7On", "Fx7Size", "Fx7Damp", "Fx7Mix"]),
                ("Fx8", "COMPRESSOR", ["Fx8On", "Fx8Threshold", "Fx8Ratio", "Fx8Mix"]),
                ("Fx9", "EQ", ["Fx9On", "Fx9Low", "Fx9Mid", "Fx9High"]),
                ("Fx10", "FILTER", ["Fx10On", "Fx10Cutoff", "Fx10Reso", "Fx10Mix"]),
            ]
            for i, (pre, cap, names) in enumerate(groups):
                col = i % 2
                row = i // 2
                bx = 8 + col * 418
                by = 8 + row * 118
                pc["bg%s" % pre] = box(bx, by, 410, 112, "Panel")
                pc["t%s" % pre] = label("%02d  %s" % (i + 1, cap), bx + 12, by + 8, 220, 16,
                                        "Accent", "Normal", align="left")
                for j, nm in enumerate(names):
                    if nm.endswith("Type"):
                        pc["o_" + nm] = optionmenu("p_" + nm, bx + 12 + j * 78, by + 44, 74, 20)
                        pc["l_" + nm] = label("TYPE", bx + 12 + j * 78, by + 66, 74, 12, "Muted")
                    else:
                        put_knob(pc, nm, bx + 16 + j * 78, by + 38, nm.replace(pre, ""), 36)

        elif page == "GLOBAL":
            pc["bg"] = box(8, 8, 828, 250, "Panel")
            pc["title"] = label("GLOBAL / PERFORMANCE", 20, 14, 320, 18, "Accent", "Normal", align="left")
            names = ["Glide", "GlideMode", "Mono", "VoiceLimit", "Sustain",
                     "PitchBendRange", "ModWheel", "Aftertouch", "Language"]
            add_grid(pc, names, 20, 46, 5, 158, 92, size=46)
            pc["info"] = box(8, 268, 828, 330, "Display")
            pc["info_t"] = label("SWS  WAVETABLE SYNTHESIZER", 24, 282, 500, 24, "Accent", "Title", align="left")
            pc["info_1"] = label("16 factory wavetables  •  2 oscillators + noise  •  2 multimode filters", 24, 320, 780, 18, "Text")
            pc["info_2"] = label("2 envelopes  •  2 LFOs  •  16-slot modulation matrix  •  10 effects", 24, 346, 780, 18, "Text")
            pc["info_3"] = label("Built with SimpleSynth framework modules and SimpleDSP DSP modules", 24, 372, 780, 18, "Muted")
            pc["info_4"] = label("Use the preset menu above to load a factory patch", 24, 398, 780, 18, "Muted")

        templates[tname] = {
            "attributes": {
                "background-color": "Background",
                "background-color-draw-style": "filled and stroked",
                "class": "CViewContainer",
                "mouse-enabled": "true",
                "opacity": "1",
                "origin": "0, 0",
                "size": "846, 606",
                "transparent": "false",
                "wants-focus": "false",
            },
            "children": pc,
        }

    doc = {
        "vstgui-ui-description": {
            "version": "1",
            "bitmaps": {},
            "fonts": {
                "Small": {"font-name": "Arial", "size": "11"},
                "Normal": {"font-name": "Arial", "size": "13"},
                "Title": {"font-name": "Arial", "size": "16"},
            },
            "colors": {
                "Background": "#0b1019ff",
                "Panel": "#131c2bff",
                "Panel 2": "#18233aff",
                "Display": "#050b14ff",
                "Accent": "#22d3eeff",
                "Muted": "#7c8aa0ff",
                "Text": "#cbd5e1ff",
                "White": "#ffffffff",
            },
            "gradients": {},
            "control-tags": control_tags,
            "custom": {
                "VST3Editor": {"Path": "editor.uidesc"},
                "UITemplateController": {"SelectedTemplate": "view_en"},
                "UIEditController": {
                    "EditViewScale": "1",
                    "EditorSize": "0, 0, 1120, 720",
                    "Version": "1",
                },
            },
            "templates": templates,
        }
    }
    return doc


def gen_uidesc():
    en = build_doc("en")
    zh = build_doc("zh")
    d_en = en["vstgui-ui-description"]
    d_zh = zh["vstgui-ui-description"]
    merged = d_en
    merged["templates"].update(d_zh["templates"])
    merged["custom"]["UITemplateController"] = {"SelectedTemplate": "view_en"}
    with open(os.path.join(RES, "editor.uidesc"), "w", encoding="utf-8") as f:
        json.dump({"vstgui-ui-description": merged}, f, indent=2, ensure_ascii=False)
        f.write("\n")


kParamProgramConst = 900


def k_param_id(name):
    for i, p in enumerate(PARAMS):
        if p[0] == name:
            return 1000 + i
    raise KeyError(name)


def optionmenu_raw(tag, x, y, w, h=18):
    return optionmenu(tag, x, y, w, h)


if __name__ == "__main__":
    os.makedirs(SRC, exist_ok=True)
    os.makedirs(RES, exist_ok=True)
    gen_parameters()
    gen_localization()
    gen_uidesc()
    print("Generated %d parameters, %d presets, %d pages." %
          (len(PARAMS), len(PRESET_NAMES), len(PAGES)))
