// プリセット音色(5分類 × 5)
#pragma once
#include "Params.h"

namespace myr
{

struct Preset { const char* name; float values[kNumPresetParams]; };

// 値の数が合わないと、ビルドの時点で止まります(つまみを足したときの数え忘れ防止)
template <typename... V>
constexpr Preset make (const char* name, V... v)
{
    static_assert (sizeof... (V) == kNumPresetParams, "preset has wrong number of values");
    return { name, { static_cast<float> (v)... } };
}

inline constexpr int kPresetsPerCategory = 5;
inline constexpr const char* kCategoryNames[] = { "DREAM", "BEDROOM", "VAPOR", "RUST", "BROKEN" };
inline constexpr int kNumCategories = 5;

// 並び: RUST{on drive tone level} TAPE{on wobble rot muffle hiss} SWAY{on mode rate depth mix}
//       HAZE{on time repeat space mix} FADE
inline constexpr Preset kPresets[] =
{
    // DREAM
    make ("DUSK PUDDLE",   0,.40,.55,.50, 1,.35,.25,.35,.08, 1,0,.35,.50,.50, 1,420,.35,.70,.40, .20),
    make ("SOFT CLOUD",    0,.30,.50,.50, 1,.20,.10,.30,.04, 1,0,.25,.60,.55, 1,520,.45,.90,.55, .10),
    make ("SLOW AIR",      0,.30,.50,.50, 0,.20,.10,.30,.04, 1,0,.15,.70,.45, 1,760,.55,.85,.50, .05),
    make ("PALE SHIMMER",  0,.30,.60,.50, 1,.25,.05,.10,.03, 1,0,.55,.35,.60, 1,310,.50,.80,.45, .08),
    make ("FAR LAKE",      1,.20,.40,.55, 1,.30,.20,.45,.06, 1,0,.20,.55,.40, 1,640,.60,.95,.60, .15),
    // BEDROOM
    make ("SMALL ROOM",    0,.30,.50,.50, 1,.20,.20,.40,.08, 0,0,.30,.40,.40, 1,180,.20,.35,.25, .20),
    make ("WARM SHEET",    1,.25,.45,.55, 1,.25,.20,.45,.08, 1,0,.30,.40,.40, 1,330,.25,.45,.28, .15),
    make ("CLEAN PLAIN",   0,.30,.50,.50, 0,.20,.10,.20,.02, 1,0,.35,.40,.45, 1,280,.22,.40,.22, .00),
    make ("LATE TAPE",     0,.30,.50,.50, 1,.45,.30,.45,.12, 0,0,.30,.40,.40, 1,430,.40,.50,.30, .25),
    make ("SLEEPY VIBE",   0,.30,.50,.50, 1,.20,.15,.50,.06, 1,1,.45,.35,1.0, 1,250,.20,.50,.25, .15),
    // VAPOR
    make ("EMPTY MALL",    0,.30,.50,.50, 1,.30,.20,.40,.05, 1,0,.20,.65,.60, 1,600,.50,.92,.58, .25),
    make ("POOL TILE",     0,.30,.60,.50, 1,.40,.15,.20,.03, 1,0,.40,.70,.65, 1,375,.55,.75,.50, .20),
    make ("OLD SIGNAL",    1,.35,.35,.50, 1,.55,.45,.65,.16, 1,0,.25,.60,.55, 1,500,.45,.70,.42, .45),
    make ("MELT SUNSET",   0,.30,.50,.50, 1,.75,.30,.45,.08, 1,1,.18,.70,1.0, 1,560,.55,.85,.48, .35),
    make ("HOLD MUSIC",    0,.30,.50,.50, 1,.45,.35,.75,.14, 1,0,.50,.45,.50, 1,220,.35,.55,.35, .50),
    // RUST
    make ("TIN AMP",       1,.55,.60,.50, 1,.15,.20,.35,.06, 0,0,.30,.40,.40, 1,140,.15,.30,.18, .20),
    make ("FUZZY BLANKET", 1,.85,.35,.42, 1,.30,.20,.45,.08, 0,0,.30,.40,.40, 1,450,.35,.75,.40, .15),
    make ("GAZE WALL",     1,.90,.50,.42, 1,.40,.20,.30,.05, 1,0,.25,.60,.55, 1,480,.55,.95,.65, .20),
    make ("CRUMB DRIVE",   1,.45,.50,.52, 0,.20,.10,.20,.02, 0,0,.30,.40,.40, 0,300,.30,.50,.30, .00),
    make ("RAIN CRUNCH",   1,.60,.45,.48, 1,.35,.30,.40,.10, 1,0,.30,.45,.45, 1,390,.35,.60,.32, .25),
    // BROKEN
    make ("DYING BATTERY", 1,.70,.25,.45, 1,.60,.70,.55,.18, 0,0,.30,.40,.40, 1,260,.30,.40,.25, .65),
    make ("CHEWED REEL",   0,.30,.50,.50, 1,1.0,.80,.50,.20, 0,0,.30,.40,.40, 1,430,.40,.60,.30, .55),
    make ("SEASICK",       0,.30,.50,.50, 1,.80,.20,.35,.08, 1,1,.62,.70,1.0, 1,340,.40,.60,.35, .30),
    make ("GHOST RADIO",   1,.50,.20,.50, 1,.50,.60,.90,.30, 1,0,.60,.50,.50, 1,720,.70,.80,.45, .70),
    make ("LAST SUMMER",   0,.30,.50,.50, 1,.55,.45,.50,.12, 1,0,.20,.60,.55, 1,880,.65,.90,.55, .90),
};

inline constexpr int kNumPresets = static_cast<int> (sizeof (kPresets) / sizeof (kPresets[0]));
static_assert (kNumPresets == kNumCategories * kPresetsPerCategory, "preset count");

} // namespace myr
