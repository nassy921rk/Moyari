// つまみ・スイッチの一覧。音の部分・画面・保存・MIDI LEARN のすべてがここを参照します。
#pragma once

namespace myr
{

enum class Kind { knob, toggle, choice };

// X(変数名, 名前, 種類, 最小, 最大, 初期値, 単位)
//   上の kNumPresetParams 個は「音色」(プリセットで入れ替わる)。残りは接続や音量の設定。
#define MYR_PARAMS(X) \
    X(rustOn,    "RUST ON",     toggle, 0.0f,  1.0f,  0.0f,  "")    \
    X(drive,     "DRIVE",       knob,   0.0f,  1.0f,  0.4f,  "")    \
    X(tone,      "TONE",        knob,   0.0f,  1.0f,  0.55f, "")    \
    X(level,     "LEVEL",       knob,   0.0f,  1.0f,  0.5f,  "")    \
    X(tapeOn,    "TAPE ON",     toggle, 0.0f,  1.0f,  1.0f,  "")    \
    X(wobble,    "WOBBLE",      knob,   0.0f,  1.0f,  0.35f, "")    \
    X(rot,       "ROT",         knob,   0.0f,  1.0f,  0.25f, "")    \
    X(muffle,    "MUFFLE",      knob,   0.0f,  1.0f,  0.35f, "")    \
    X(hiss,      "HISS",        knob,   0.0f,  1.0f,  0.08f, "")    \
    X(swayOn,    "SWAY ON",     toggle, 0.0f,  1.0f,  1.0f,  "")    \
    X(swayMode,  "SWAY MODE",   choice, 0.0f,  1.0f,  0.0f,  "")    \
    X(rate,      "RATE",        knob,   0.0f,  1.0f,  0.35f, "")    \
    X(depth,     "DEPTH",       knob,   0.0f,  1.0f,  0.5f,  "")    \
    X(swayMix,   "SWAY MIX",    knob,   0.0f,  1.0f,  0.5f,  "")    \
    X(hazeOn,    "HAZE ON",     toggle, 0.0f,  1.0f,  1.0f,  "")    \
    X(time,      "TIME",        knob,  40.0f, 1000.0f, 420.0f, "ms") \
    X(repeat,    "REPEAT",      knob,   0.0f,  0.9f,  0.35f, "")    \
    X(space,     "SPACE",       knob,   0.0f,  1.0f,  0.7f,  "")    \
    X(hazeMix,   "HAZE MIX",    knob,   0.0f,  1.0f,  0.4f,  "")    \
    X(fade,      "FADE",        knob,   0.0f,  1.0f,  0.2f,  "")    \
    /* ここから下はプリセットを切り替えても変わりません */ \
    X(input,     "INPUT",       knob, -18.0f, 18.0f,  0.0f,  "dB")  \
    X(output,    "OUTPUT",      knob, -18.0f, 18.0f,  0.0f,  "dB")  \
    X(inSource,  "IN SOURCE",   choice, 0.0f,  2.0f,  0.0f,  "")

struct Params
{
#define MYR_FIELD(id, label, kind, lo, hi, def, unit) float id = def;
    MYR_PARAMS (MYR_FIELD)
#undef MYR_FIELD
};

struct ParamInfo
{
    const char* id;
    const char* label;
    Kind kind;
    float min, max, def;
    const char* unit;
    float Params::* field;
};

inline constexpr ParamInfo kParams[] =
{
#define MYR_INFO(id, label, kind, lo, hi, def, unit) { #id, label, Kind::kind, lo, hi, def, unit, &Params::id },
    MYR_PARAMS (MYR_INFO)
#undef MYR_INFO
};

enum ParamIndex
{
#define MYR_ENUM(id, label, kind, lo, hi, def, unit) p_##id,
    MYR_PARAMS (MYR_ENUM)
#undef MYR_ENUM
    kNumParams
};

inline constexpr int kNumPresetParams = p_input;   // 先頭からここまでがプリセット

inline constexpr const char* kSwayModeNames[] = { "CHORUS", "VIBE" };
inline constexpr const char* kInSourceNames[] = { "MONO 1", "MONO 2", "STEREO" };

} // namespace myr
