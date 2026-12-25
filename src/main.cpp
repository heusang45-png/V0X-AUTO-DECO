#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace geode::prelude;

namespace vox {

static constexpr int VOX_TAG_GROUP = 999;
static constexpr int CH_FILL       = 901;
static constexpr int CH_PRIM       = 902;
static constexpr int CH_SEC        = 903;
static constexpr int CH_CORE       = 904;
static constexpr int CH_GLOW       = 905;
static constexpr int CH_DARK       = 906;
static constexpr int CH_MC0        = 907; // Violet / Magenta
static constexpr int CH_MC1        = 908; // Cyan / Blue
static constexpr int CH_MC2        = 909; // Lime / Green
static constexpr int CH_MC3        = 910; // Yellow / Orange
static constexpr int CH_FISH       = 911;
static constexpr float CELL        = 30.0f;
static constexpr float PI          = 3.14159265f;

template <typename T>
inline T vclamp(T v, T lo, T hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

struct RGB {
    int r, g, b;
};

inline ccColor3B toC3(RGB c) {
    return ccc3(
        static_cast<GLubyte>(vclamp(c.r, 0, 255)),
        static_cast<GLubyte>(vclamp(c.g, 0, 255)),
        static_cast<GLubyte>(vclamp(c.b, 0, 255))
    );
}

inline ccColor4F toC4F(RGB c, float a = 1.0f) {
    return ccc4f(
        vclamp(c.r, 0, 255) / 255.0f,
        vclamp(c.g, 0, 255) / 255.0f,
        vclamp(c.b, 0, 255) / 255.0f,
        vclamp(a, 0.0f, 1.0f)
    );
}

inline RGB mixRGB(RGB a, RGB b, float t) {
    t = vclamp(t, 0.0f, 1.0f);
    return {
        static_cast<int>(a.r + (b.r - a.r) * t),
        static_cast<int>(a.g + (b.g - a.g) * t),
        static_cast<int>(a.b + (b.b - a.b) * t)
    };
}

inline RGB brighten(RGB c, float f) {
    return {
        vclamp(static_cast<int>(c.r * f), 0, 255),
        vclamp(static_cast<int>(c.g * f), 0, 255),
        vclamp(static_cast<int>(c.b * f), 0, 255)
    };
}

// =========================================================================
// Modes, Themes & Color Palettes
// =========================================================================

enum class DecoMode : int {
    Theme = 0,
    Polos,
    Mode3D,
    Coral,
    Reef,
    Anathema,
    BlackHole,
    Fish
};

static constexpr int MODE_COUNT = 8;
static const char* MODE_NAMES[MODE_COUNT] = {
    "Theme", "Polos", "3D", "Coral", "Reef", "Anathema", "B.Hole", "Fish"
};

struct ThemeDef {
    const char* name;
    RGB bg;
    RGB fill;
    RGB prim;
    RGB sec;
    RGB glow;
    int pattern; // 0..9 procedural style
};

static constexpr int THEME_COUNT = 30;
static const ThemeDef THEMES[THEME_COUNT] = {
    { "Amethyst", {22, 8, 36},  {18, 10, 28}, {185, 85, 255},  {255, 165, 255}, {150, 50, 255},  0 },
    { "Cosmic",   {8, 10, 28},  {10, 12, 26}, {120, 160, 255}, {255, 195, 255}, {90, 110, 255},  1 },
    { "Lava",     {28, 10, 6},  {20, 8, 6},   {255, 105, 30},  {255, 210, 60},  {255, 65, 10},   2 },
    { "Ice",      {10, 24, 42}, {10, 20, 34}, {110, 220, 255}, {225, 248, 255}, {70, 185, 255},  3 },
    { "Jungle",   {10, 26, 14}, {10, 20, 12}, {75, 220, 95},   {175, 255, 140}, {45, 190, 75},   4 },
    { "Temple",   {28, 18, 6},  {22, 14, 6},  {255, 195, 55},  {255, 235, 140}, {245, 155, 25},  5 },
    { "Circuit",  {8, 22, 18},  {6, 16, 14},  {65, 255, 180},  {110, 220, 255}, {40, 240, 165},  6 },
    { "Castle",   {18, 20, 26}, {18, 18, 24}, {160, 175, 200}, {220, 230, 245}, {120, 135, 165}, 7 },
    { "Candy",    {34, 12, 30}, {26, 10, 22}, {255, 95, 195},  {255, 225, 245}, {255, 65, 165},  8 },
    { "Ocean",    {6, 22, 38},  {6, 16, 28},  {40, 200, 255},  {145, 250, 255}, {20, 165, 245},  9 },
    { "Industri", {22, 20, 12}, {16, 15, 10}, {255, 210, 45},  {255, 130, 35},  {230, 175, 25},  8 },
    { "Sakura",   {32, 14, 24}, {22, 10, 18}, {255, 155, 195}, {255, 230, 240}, {255, 120, 175}, 1 },
    { "Desert",   {34, 20, 10}, {24, 14, 8},  {255, 175, 85},  {255, 225, 160}, {235, 140, 55},  9 },
    { "Toxic",    {10, 26, 10}, {8, 18, 8},   {145, 255, 45},  {210, 255, 140}, {100, 235, 20},  4 },
    { "Steam",    {24, 18, 14}, {18, 13, 10}, {220, 150, 85},  {255, 210, 155}, {195, 115, 55},  5 },
    { "Void",     {10, 6, 18},  {4, 2, 10},   {150, 105, 255}, {255, 110, 210}, {120, 65, 255},  3 },
    { "Neon",     {22, 8, 34},  {14, 6, 22},  {255, 80, 215},  {70, 235, 255},  {255, 55, 200},  8 },
    { "Snow",     {18, 28, 42}, {14, 22, 32}, {210, 240, 255}, {255, 255, 255}, {145, 215, 255}, 0 },
    { "Blood",    {26, 6, 8},   {16, 4, 6},   {255, 45, 65},   {255, 130, 140}, {225, 20, 45},   2 },
    { "Forest",   {10, 22, 12}, {8, 16, 10},  {115, 225, 95},  {215, 255, 175}, {80, 195, 65},   4 },
    { "Gothic",   {18, 8, 20},  {12, 6, 14},  {255, 65, 115},  {215, 200, 220}, {215, 35, 85},   7 },
    { "Matrix",   {4, 18, 10},  {4, 12, 6},   {50, 255, 110},  {185, 255, 205}, {25, 235, 85},   6 },
    { "Sunset",   {30, 12, 24}, {20, 8, 16},  {255, 130, 55},  {255, 220, 95},  {255, 75, 125},  9 },
    { "Crypt",    {12, 20, 16}, {10, 14, 12}, {130, 205, 155}, {210, 240, 220}, {90, 165, 125},  7 },
    { "Cloudy",   {18, 34, 52}, {16, 26, 40}, {160, 225, 255}, {245, 252, 255}, {105, 200, 255}, 9 },
    { "Honey",    {26, 18, 6},  {18, 12, 4},  {255, 205, 45},  {255, 240, 150}, {240, 165, 20},  5 },
    { "Rave",     {14, 8, 28},  {10, 6, 18},  {255, 65, 225},  {70, 255, 230},  {145, 75, 255},  3 },
    { "Marble",   {22, 24, 30}, {16, 18, 24}, {215, 225, 240}, {255, 255, 255}, {165, 180, 210}, 3 },
    { "Thunder",  {12, 16, 30}, {10, 12, 22}, {255, 235, 65},  {140, 215, 255}, {255, 210, 35},  2 },
    { "Royal",    {26, 14, 42}, {14, 8, 24},  {255, 215, 70},  {255, 242, 170}, {255, 185, 35},  5 },
};

struct PalettePreset {
    const char* name;
    RGB bg;
    RGB prim;
    RGB sec;
    bool rainbow;
};

static constexpr int PALETTE_COUNT = 17;
static const PalettePreset PALETTES[PALETTE_COUNT] = {
    { "Theme",    {0, 0, 0},    {0, 0, 0},       {0, 0, 0},       false },
    { "Rainbow",  {10, 10, 24}, {255, 60, 220},  {60, 245, 255},  true  },
    { "Void",     {8, 4, 18},   {145, 100, 255}, {255, 95, 200},  false },
    { "R.Pink",   {24, 8, 16},  {255, 75, 130},  {255, 190, 215}, false },
    { "Violet",   {18, 8, 28},  {190, 65, 255},  {255, 155, 255}, false },
    { "Crimson",  {24, 6, 8},   {255, 45, 65},   {255, 155, 145}, false },
    { "Cyber",    {6, 18, 28},  {40, 225, 255},  {255, 70, 210},  false },
    { "Emerald",  {6, 20, 12},  {45, 245, 135},  {185, 255, 210}, false },
    { "Gold",     {24, 16, 4},  {255, 205, 45},  {255, 240, 155}, false },
    { "Inferno",  {24, 8, 4},   {255, 95, 25},   {255, 220, 75},  false },
    { "Toxic",    {8, 20, 6},   {150, 255, 45},  {225, 255, 150}, false },
    { "Ice",      {8, 20, 32},  {110, 220, 255}, {235, 250, 255}, false },
    { "Sakura",   {26, 12, 20}, {255, 145, 195}, {255, 230, 242}, false },
    { "Aqua",     {6, 22, 24},  {45, 240, 225},  {180, 255, 250}, false },
    { "Silver",   {18, 20, 24}, {205, 215, 230}, {255, 255, 255}, false },
    { "Sunset",   {24, 10, 20}, {255, 120, 55},  {255, 210, 110}, false },
    { "Obsidian", {6, 6, 8},    {185, 185, 200}, {100, 100, 120}, false },
};

// =========================================================================
// Config & Persistence
// =========================================================================

struct Config {
    int themeIdx      = 16;   // 17 Neon default
    int mode          = 0;    // DecoMode
    int paletteIdx    = 0;    // 0 = Theme Default, 1 = Rainbow
    int objLimit      = 2500;
    int detail        = 3;    // 0=LOW, 1=MED, 2=HIGH, 3=ULTRA
    int bgStyle       = 0;    // 0=Auto, 1=Dark, 2=Void, 3=Neon, 4=Ocean
    int zLayerIdx     = 2;    // 0=B3,1=B2,2=B1,3=T1,4=T2,5=T3
    int glowLevel     = 2;    // 1=1x, 2=2x, 3=3x
    int lang          = 0;    // 0=ID, 1=EN, 2=ES, 3=RU

    bool useCustomRGB = false;
    RGB primRGB       = {255, 80, 215};
    RGB secRGB        = {70, 235, 255};

    // Active deco toggles
    bool doBlk        = true;
    bool doSlp        = true;
    bool doSpk        = true;
    bool doSaw        = true;
    bool doOrb        = true;
    bool doPad        = true;
    bool doPrt        = true;
    bool do3D         = true;
    bool doFX         = true;
    bool doBHole      = false;
    bool doFish       = false;
    bool doMulti      = false;

    // Hide base toggles
    bool hideBlk      = true;
    bool hideSlp      = true;
    bool hideHaz      = true;
    bool hideOrb      = false;
    bool hidePad      = false;
    bool hidePrt      = false;

    // Settings toggles
    bool seamless     = true;
    bool bgOverride   = true;
    bool rotSaws      = true;
    bool airBeams     = true;
};

static Config gCfg;

static void saveCfg() {
    auto* m = Mod::get();
    m->setSavedValue<int>("v10-theme", gCfg.themeIdx);
    m->setSavedValue<int>("v10-mode", gCfg.mode);
    m->setSavedValue<int>("v10-pal", gCfg.paletteIdx);
    m->setSavedValue<int>("v10-limit", gCfg.objLimit);
    m->setSavedValue<int>("v10-detail", gCfg.detail);
    m->setSavedValue<int>("v10-bgstyle", gCfg.bgStyle);
    m->setSavedValue<int>("v10-zlayer", gCfg.zLayerIdx);
    m->setSavedValue<int>("v10-glow", gCfg.glowLevel);
    m->setSavedValue<int>("v10-lang", gCfg.lang);
    m->setSavedValue<bool>("v10-crgb", gCfg.useCustomRGB);
    m->setSavedValue<int>("v10-pr", gCfg.primRGB.r);
    m->setSavedValue<int>("v10-pg", gCfg.primRGB.g);
    m->setSavedValue<int>("v10-pb", gCfg.primRGB.b);
    m->setSavedValue<int>("v10-sr", gCfg.secRGB.r);
    m->setSavedValue<int>("v10-sg", gCfg.secRGB.g);
    m->setSavedValue<int>("v10-sb", gCfg.secRGB.b);
    m->setSavedValue<bool>("v10-blk", gCfg.doBlk);
    m->setSavedValue<bool>("v10-slp", gCfg.doSlp);
    m->setSavedValue<bool>("v10-spk", gCfg.doSpk);
    m->setSavedValue<bool>("v10-saw", gCfg.doSaw);
    m->setSavedValue<bool>("v10-orb", gCfg.doOrb);
    m->setSavedValue<bool>("v10-pad", gCfg.doPad);
    m->setSavedValue<bool>("v10-prt", gCfg.doPrt);
    m->setSavedValue<bool>("v10-3d", gCfg.do3D);
    m->setSavedValue<bool>("v10-fx", gCfg.doFX);
    m->setSavedValue<bool>("v10-bh", gCfg.doBHole);
    m->setSavedValue<bool>("v10-fish", gCfg.doFish);
    m->setSavedValue<bool>("v10-multi", gCfg.doMulti);
    m->setSavedValue<bool>("v10-hblk", gCfg.hideBlk);
    m->setSavedValue<bool>("v10-hslp", gCfg.hideSlp);
    m->setSavedValue<bool>("v10-hhaz", gCfg.hideHaz);
    m->setSavedValue<bool>("v10-horb", gCfg.hideOrb);
    m->setSavedValue<bool>("v10-hpad", gCfg.hidePad);
    m->setSavedValue<bool>("v10-hprt", gCfg.hidePrt);
    m->setSavedValue<bool>("v10-seam", gCfg.seamless);
    m->setSavedValue<bool>("v10-bgo", gCfg.bgOverride);
    m->setSavedValue<bool>("v10-rots", gCfg.rotSaws);
    m->setSavedValue<bool>("v10-beams", gCfg.airBeams);
}

static void loadCfg() {
    auto* m = Mod::get();
    gCfg.themeIdx     = vclamp(m->getSavedValue<int>("v10-theme", 16), 0, THEME_COUNT - 1);
    gCfg.mode         = vclamp(m->getSavedValue<int>("v10-mode", 0), 0, MODE_COUNT - 1);
    gCfg.paletteIdx   = vclamp(m->getSavedValue<int>("v10-pal", 0), 0, PALETTE_COUNT - 1);
    gCfg.objLimit     = vclamp(m->getSavedValue<int>("v10-limit", 2500), 250, 10000);
    gCfg.detail       = vclamp(m->getSavedValue<int>("v10-detail", 3), 0, 3);
    gCfg.bgStyle      = vclamp(m->getSavedValue<int>("v10-bgstyle", 0), 0, 4);
    gCfg.zLayerIdx    = vclamp(m->getSavedValue<int>("v10-zlayer", 2), 0, 5);
    gCfg.glowLevel    = vclamp(m->getSavedValue<int>("v10-glow", 2), 1, 3);
    gCfg.lang         = vclamp(m->getSavedValue<int>("v10-lang", 0), 0, 3);
    gCfg.useCustomRGB = m->getSavedValue<bool>("v10-crgb", false);
    gCfg.primRGB      = {
        vclamp(m->getSavedValue<int>("v10-pr", 255), 0, 255),
        vclamp(m->getSavedValue<int>("v10-pg", 80), 0, 255),
        vclamp(m->getSavedValue<int>("v10-pb", 215), 0, 255)
    };
    gCfg.secRGB       = {
        vclamp(m->getSavedValue<int>("v10-sr", 70), 0, 255),
        vclamp(m->getSavedValue<int>("v10-sg", 235), 0, 255),
        vclamp(m->getSavedValue<int>("v10-sb", 255), 0, 255)
    };
    gCfg.doBlk        = m->getSavedValue<bool>("v10-blk", true);
    gCfg.doSlp        = m->getSavedValue<bool>("v10-slp", true);
    gCfg.doSpk        = m->getSavedValue<bool>("v10-spk", true);
    gCfg.doSaw        = m->getSavedValue<bool>("v10-saw", true);
    gCfg.doOrb        = m->getSavedValue<bool>("v10-orb", true);
    gCfg.doPad        = m->getSavedValue<bool>("v10-pad", true);
    gCfg.doPrt        = m->getSavedValue<bool>("v10-prt", true);
    gCfg.do3D         = m->getSavedValue<bool>("v10-3d", true);
    gCfg.doFX         = m->getSavedValue<bool>("v10-fx", true);
    gCfg.doBHole      = m->getSavedValue<bool>("v10-bh", false);
    gCfg.doFish       = m->getSavedValue<bool>("v10-fish", false);
    gCfg.doMulti      = m->getSavedValue<bool>("v10-multi", false);
    gCfg.hideBlk      = m->getSavedValue<bool>("v10-hblk", true);
    gCfg.hideSlp      = m->getSavedValue<bool>("v10-hslp", true);
    gCfg.hideHaz      = m->getSavedValue<bool>("v10-hhaz", true);
    gCfg.hideOrb      = m->getSavedValue<bool>("v10-horb", false);
    gCfg.hidePad      = m->getSavedValue<bool>("v10-hpad", false);
    gCfg.hidePrt      = m->getSavedValue<bool>("v10-hprt", false);
    gCfg.seamless     = m->getSavedValue<bool>("v10-seam", true);
    gCfg.bgOverride   = m->getSavedValue<bool>("v10-bgo", true);
    gCfg.rotSaws      = m->getSavedValue<bool>("v10-rots", true);
    gCfg.airBeams     = m->getSavedValue<bool>("v10-beams", true);
}

struct ActiveColors {
    RGB bg;
    RGB fill;
    RGB prim;
    RGB sec;
    RGB core;
    RGB glow;
    RGB dark;
    RGB mc[4];
    bool multi;
};

static ActiveColors resolveColors(int themeIdx, int mode, int palIdx) {
    const auto& th = THEMES[vclamp(themeIdx, 0, THEME_COUNT - 1)];
    ActiveColors a;
    a.bg   = th.bg;
    a.fill = th.fill;
    a.prim = th.prim;
    a.sec  = th.sec;
    a.glow = th.glow;
    a.core = {255, 255, 255};
    a.dark = {5, 4, 10};
    a.multi = gCfg.doMulti || (palIdx == 1);

    // Classic mode color tuning if user keeps theme default palette
    if (palIdx == 0 && !gCfg.useCustomRGB) {
        auto m = static_cast<DecoMode>(mode);
        if (m == DecoMode::Coral) {
            a.bg = {10, 18, 34}; a.fill = {18, 12, 28};
            a.prim = {255, 95, 145}; a.sec = {60, 235, 215}; a.glow = {255, 70, 130};
        } else if (m == DecoMode::Reef) {
            a.bg = {4, 24, 38}; a.fill = {6, 18, 28};
            a.prim = {40, 235, 225}; a.sec = {120, 255, 145}; a.glow = {20, 195, 240};
        } else if (m == DecoMode::Anathema) {
            a.bg = {10, 6, 12}; a.fill = {8, 6, 10};
            a.prim = {165, 65, 85}; a.sec = {115, 110, 125}; a.glow = {135, 35, 60};
            a.core = {215, 195, 205};
        } else if (m == DecoMode::BlackHole) {
            a.bg = {16, 4, 12}; a.fill = {6, 3, 8};
            a.prim = {255, 90, 135}; a.sec = {255, 185, 205}; a.glow = {255, 55, 110};
        } else if (m == DecoMode::Fish) {
            a.bg = {4, 20, 40}; a.fill = {6, 16, 30};
            a.prim = {65, 215, 255}; a.sec = {255, 165, 65}; a.glow = {45, 180, 255};
        }
    }

    if (palIdx > 0 && palIdx < PALETTE_COUNT) {
        const auto& p = PALETTES[palIdx];
        a.bg   = p.bg;
        a.prim = p.prim;
        a.sec  = p.sec;
        a.glow = brighten(p.prim, 1.05f);
        a.fill = mixRGB(p.bg, {4, 4, 8}, 0.5f);
        if (p.rainbow) a.multi = true;
    }

    if (gCfg.useCustomRGB) {
        a.prim = gCfg.primRGB;
        a.sec  = gCfg.secRGB;
        a.glow = mixRGB(a.prim, a.sec, 0.35f);
    }

    if (gCfg.bgStyle == 1) a.bg = {8, 8, 12};
    else if (gCfg.bgStyle == 2) a.bg = {6, 3, 14};
    else if (gCfg.bgStyle == 3) a.bg = {20, 6, 34};
    else if (gCfg.bgStyle == 4) a.bg = {4, 20, 38};

    // Rainbow / Multi-color channels matching vibrant multicolor reference
    a.mc[0] = {205, 65, 255};  // Purple-magenta
    a.mc[1] = {45, 235, 255};  // Cyan-blue
    a.mc[2] = {105, 255, 85};  // Lime-green
    a.mc[3] = {255, 210, 45};  // Yellow-gold
    return a;
}

// =========================================================================
// Localization (ID / EN / ES / RU)
// =========================================================================

static const char* LANG_CODES[4] = { "ID", "EN", "ES", "RU" };

static const char* tr(int id) {
    // 0:tabDeco 1:tabLimit 2:tabColor 3:tabSet 4:clear 5:bgOn 6:bgOff 7:decorate
    // 8:limit 9:detail 10:bgStyle 11:layer 12:themeDef 13:multi 14:seamless
    // 15:glow 16:rotSaw 17:beams 18:resetBtn 19:resetAll 20:preview 21:modes
    // 22:doneMsg 23:noObj 24:cleared 25:colorHelp
    static const char* T[4][26] = {
        {
            "DECO", "LIMIT OBJEK", "WARNA", "SETELAN", "HAPUS", "BG: ON", "BG: OFF", "DEKORASI!",
            "Limit Obj", "Detail", "Gaya BG", "Layer", "WARNA TEMA", "WARNA-WARNI", "Nyambung",
            "Glow", "Putar Saw", "Sinar FX", "RESET TOMBOL", "RESET SEMUA", "PREVIEW", "MODE KLASIK",
            "Selesai! Objek:", "Tidak ada objek!", "Deco dihapus!", "Preset & Custom RGB"
        },
        {
            "DECO", "OBJ LIMIT", "COLOR", "SETTINGS", "CLEAR", "BG: ON", "BG: OFF", "DECORATE!",
            "Obj Limit", "Detail", "BG Style", "Layer", "THEME DEF", "MULTICOLOR", "Seamless",
            "Glow", "Spin Saws", "Air Beams", "RESET BUTTON", "RESET ALL", "PREVIEW", "CLASSIC MODES",
            "Done! Objects:", "No objects!", "Deco cleared!", "Presets & Custom RGB"
        },
        {
            "DECO", "LIMITE OBJ", "COLOR", "AJUSTES", "BORRAR", "BG: ON", "BG: OFF", "DECORAR!",
            "Limite Obj", "Detalle", "Fondo", "Capa", "TEMA BASE", "MULTICOLOR", "Continuo",
            "Glow", "Girar Sierras", "Rayos FX", "RESET BOTON", "RESET TODO", "VISTA", "MODOS",
            "Listo! Objetos:", "Sin objetos!", "Borrado!", "Paletas y RGB"
        },
        {
            "DECO", "LIMIT", "COLOR", "OPTS", "CLEAR", "BG: ON", "BG: OFF", "CREATE!",
            "Obj Limit", "Detail", "BG Style", "Layer", "THEME DEF", "RAINBOW", "Seamless",
            "Glow", "Spin Saws", "FX Beams", "RESET BTN", "RESET ALL", "PREVIEW", "MODES",
            "Done! Objs:", "No objects!", "Cleared!", "Palettes & RGB"
        }
    };
    return T[vclamp(gCfg.lang, 0, 3)][id];
}

// =========================================================================
// Object Classification
// =========================================================================

static bool isSawID(int id) {
    switch (id) {
        case 88: case 89: case 98:
        case 186: case 187: case 188:
        case 397: case 398: case 399:
        case 678: case 679: case 680:
        case 740: case 741: case 742:
        case 1705: case 1706: case 1707:
        case 1708: case 1709: case 1710:
        case 1734: case 1735: case 1736:
            return true;
        default:
            return false;
    }
}

static bool isOrbID(int id) {
    switch (id) {
        case 36: case 84: case 141: case 1022:
        case 1330: case 1333: case 1704: case 1751:
            return true;
        default:
            return false;
    }
}

static bool isPadID(int id) {
    switch (id) {
        case 35: case 67: case 140: case 1332:
            return true;
        default:
            return false;
    }
}

static bool isPortalID(int id) {
    switch (id) {
        case 10: case 11: case 12: case 13:
        case 45: case 46: case 47:
        case 99: case 101: case 111:
        case 286: case 287:
        case 660: case 745: case 747: case 749:
        case 1331: case 1933:
            return true;
        default:
            return false;
    }
}

static bool hasVoxGroup(GameObject* obj) {
    if (!obj || !obj->m_groups) return false;
    for (int i = 0; i < obj->m_groupCount && i < 10; ++i) {
        if ((*obj->m_groups)[i] == VOX_TAG_GROUP) return true;
    }
    return false;
}

// =========================================================================
// Procedural GD Object Builder (100% safe ID 211 vector + 899/1346 triggers)
// =========================================================================

static inline long long cellKey(int gx, int gy) {
    return (static_cast<long long>(gx) << 32) ^ static_cast<unsigned int>(gy);
}

static int zLayerValue(int idx) {
    static const int Z[6] = { -1, 1, 3, 5, 7, 9 }; // B3, B2, B1, T1, T2, T3
    return Z[vclamp(idx, 0, 5)];
}

struct Builder {
    std::ostringstream out;
    int used  = 0;
    int limit = 2500;
    int nextGrp = 850;
    int zLayer  = 3;
    int elayer  = 0;
    ActiveColors col;
    float glowScale = 1.0f;

    bool can(int n = 1) const { return used + n <= limit; }

    void fmtNum(float v) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.2f", v);
        out << buf;
    }

    void addColorTrigger(int chID, RGB c, float op, bool blend, float x, float y) {
        out << "1,899,2,"; fmtNum(x);
        out << ",3,"; fmtNum(y);
        out << ",7," << vclamp(c.r, 0, 255)
            << ",8," << vclamp(c.g, 0, 255)
            << ",9," << vclamp(c.b, 0, 255)
            << ",10,0,17," << (blend ? 1 : 0)
            << ",23," << chID
            << ",35,"; fmtNum(vclamp(op, 0.0f, 1.0f));
        out << ",57," << VOX_TAG_GROUP << ";";
        ++used;
    }

    void addRect(float cx, float cy, float w, float h, float rotDeg, int ch, int zOff, int zOrd, int extraGrp = 0) {
        if (!can() || w <= 0.1f || h <= 0.1f) return;
        out << "1,211,2,"; fmtNum(cx);
        out << ",3,"; fmtNum(cy);
        if (std::fabs(rotDeg) > 0.05f) {
            out << ",6,"; fmtNum(rotDeg);
        }
        out << ",20," << elayer
            << ",21," << ch
            << ",24," << (zLayer + zOff)
            << ",25," << zOrd
            << ",128,"; fmtNum(w / CELL);
        out << ",129,"; fmtNum(h / CELL);
        out << ",57," << VOX_TAG_GROUP;
        if (extraGrp > 0) out << "." << extraGrp;
        out << ";";
        ++used;
    }

    void addLine(float x1, float y1, float x2, float y2, float thick, int ch, int zOff, int zOrd, int extraGrp = 0) {
        float dx = x2 - x1;
        float dy = y2 - y1;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 0.5f) return;
        // GD string key 6 is clockwise degrees
        float ang = -std::atan2(dy, dx) * (180.0f / PI);
        addRect((x1 + x2) * 0.5f, (y1 + y2) * 0.5f, len + thick * 0.45f, thick, ang, ch, zOff, zOrd, extraGrp);
    }

    void addGlowLine(float x1, float y1, float x2, float y2, float coreThick, int chCore, int chGlow, int zOff, int zOrd) {
        if (gCfg.glowLevel >= 2 && can(2)) {
            addLine(x1, y1, x2, y2, coreThick * (3.0f + gCfg.glowLevel * 1.4f), CH_GLOW, zOff, zOrd - 4);
        }
        if (can()) {
            addLine(x1, y1, x2, y2, coreThick * (1.8f + gCfg.glowLevel * 0.6f), chGlow, zOff, zOrd - 2);
        }
        addLine(x1, y1, x2, y2, coreThick, chCore, zOff, zOrd);
    }

    void addRing(float cx, float cy, float rx, float ry, float tiltDeg, float thick, int segs, int ch, int zOff, int zOrd, int extraGrp = 0) {
        float tilt = tiltDeg * (PI / 180.0f);
        float ct = std::cos(tilt), st = std::sin(tilt);
        for (int i = 0; i < segs && can(); ++i) {
            float a0 = (2.0f * PI * i) / segs;
            float a1 = (2.0f * PI * (i + 1)) / segs;
            float lx0 = std::cos(a0) * rx, ly0 = std::sin(a0) * ry;
            float lx1 = std::cos(a1) * rx, ly1 = std::sin(a1) * ry;
            float x0 = cx + lx0 * ct - ly0 * st;
            float y0 = cy + lx0 * st + ly0 * ct;
            float x1 = cx + lx1 * ct - ly1 * st;
            float y1 = cy + lx1 * st + ly1 * ct;
            addLine(x0, y0, x1, y1, thick, ch, zOff, zOrd, extraGrp);
        }
    }

    void addDiamond(float cx, float cy, float rx, float ry, float thick, int ch, int zOff, int zOrd) {
        addLine(cx, cy + ry, cx + rx, cy, thick, ch, zOff, zOrd);
        addLine(cx + rx, cy, cx, cy - ry, thick, ch, zOff, zOrd);
        addLine(cx, cy - ry, cx - rx, cy, thick, ch, zOff, zOrd);
        addLine(cx - rx, cy, cx, cy + ry, thick, ch, zOff, zOrd);
    }

    void addRotateTrigger(int targetGrp, int centerGrp, float x, float y) {
        if (!can()) return;
        out << "1,1346,2,"; fmtNum(x);
        out << ",3,"; fmtNum(y);
        out << ",10,12,51," << targetGrp
            << ",68,0,69,4,70,1,71," << centerGrp
            << ",57," << VOX_TAG_GROUP << ";";
        ++used;
    }

    void addFish(float cx, float cy, float sz, int dir, int chBody, int chFin, int zOff, int zOrd) {
        float d = dir >= 0 ? 1.0f : -1.0f;
        // Diamond fish body + forked tail + glowing dorsal + eye dot
        addRect(cx, cy, sz * 1.15f, sz * 0.72f, 45.0f, chBody, zOff, zOrd);
        addLine(cx - d * sz * 0.55f, cy, cx - d * sz * 1.15f, cy + sz * 0.52f, sz * 0.24f, chFin, zOff, zOrd - 1);
        addLine(cx - d * sz * 0.55f, cy, cx - d * sz * 1.15f, cy - sz * 0.52f, sz * 0.24f, chFin, zOff, zOrd - 1);
        addLine(cx - d * sz * 0.1f, cy + sz * 0.42f, cx - d * sz * 0.45f, cy + sz * 0.72f, sz * 0.18f, chFin, zOff, zOrd - 1);
        addRect(cx + d * sz * 0.34f, cy + sz * 0.10f, sz * 0.18f, sz * 0.18f, 0.0f, CH_CORE, zOff, zOrd + 1);
    }

    void addCoralBranch(float bx, float by, float dirAngleDeg, float len, int ch, int zOff, int zOrd) {
        float rad = dirAngleDeg * (PI / 180.0f);
        float tx = bx + std::cos(rad) * len;
        float ty = by + std::sin(rad) * len;
        addLine(bx, by, tx, ty, 3.0f, ch, zOff, zOrd);
        if (can(2)) {
            float l1 = len * 0.55f;
            float rL = (dirAngleDeg + 34.0f) * (PI / 180.0f);
            float rR = (dirAngleDeg - 32.0f) * (PI / 180.0f);
            float mx = (bx + tx) * 0.5f, my = (by + ty) * 0.5f;
            addLine(mx, my, mx + std::cos(rL) * l1, my + std::sin(rL) * l1, 2.2f, ch, zOff, zOrd);
            addLine(mx, my, mx + std::cos(rR) * l1, my + std::sin(rR) * l1, 2.2f, ch, zOff, zOrd);
        }
        addRect(tx, ty, 4.0f, 4.0f, 45.0f, CH_CORE, zOff, zOrd + 1);
    }

    int pickAccent(float wx, float wy, bool useSec) const {
        if (col.multi) {
            int band = static_cast<int>(std::floor((wx + wy * 0.35f) / 150.0f)) & 3;
            if (useSec) band = (band + 1) & 3;
            return CH_MC0 + band;
        }
        return useSec ? CH_SEC : CH_PRIM;
    }
};

// Apply ColorActions immediately in editor memory so colors show before Play
static void applyEditorColorAction(LevelEditorLayer* lel, int chID, RGB c, float op, bool blend) {
    if (!lel || !lel->m_levelSettings || !lel->m_levelSettings->m_effectManager) return;
    if (auto* ca = lel->m_levelSettings->m_effectManager->getColorAction(chID)) {
        ca->m_fromColor   = toC3(c);
        ca->m_toColor     = toC3(c);
        ca->m_fromOpacity = vclamp(op, 0.0f, 1.0f);
        ca->m_toOpacity   = vclamp(op, 0.0f, 1.0f);
        ca->m_blending    = blend;
    }
}

static void clearGeneratedDeco() {
    auto* lel = LevelEditorLayer::get();
    if (!lel || !lel->m_objects) return;
    std::vector<GameObject*> toRemove;
    for (auto* obj : CCArrayExt<GameObject*>(lel->m_objects)) {
        if (hasVoxGroup(obj)) {
            toRemove.push_back(obj);
        }
    }
    for (auto* obj : toRemove) {
        lel->removeObject(obj, false);
    }
    if (auto* ui = EditorUI::get()) {
        ui->updateButtons();
    }
}

static int runAutoDeco() {
    auto* lel = LevelEditorLayer::get();
    auto* ui  = EditorUI::get();
    if (!lel || !lel->m_objects) return -1;

    // Gather target objects (selection if present, otherwise whole level)
    std::vector<GameObject*> targets;
    if (ui) {
        if (auto* sel = ui->getSelectedObjects()) {
            if (sel->count() > 0) {
                for (auto* o : CCArrayExt<GameObject*>(sel)) {
                    if (o && !hasVoxGroup(o)) targets.push_back(o);
                }
            }
        }
    }
    if (targets.empty()) {
        for (auto* o : CCArrayExt<GameObject*>(lel->m_objects)) {
            if (o && !hasVoxGroup(o)) targets.push_back(o);
        }
    }
    if (targets.empty()) return 0;

    std::vector<GameObject*> solids, slopes, spikes, saws, orbs, pads, portals;
    std::unordered_set<long long> solidSet;
    struct GridCell { int gx, gy; float x, y; };
    std::vector<GridCell> solidCells;

    float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;

    for (auto* obj : targets) {
        int id = obj->m_objectID;
        if (id == 899 || id == 1346 || id == 901 || id == 1006 || id == 1007) continue;
        CCPoint p = obj->getPosition();
        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);

        auto t = obj->m_objectType;
        if (isSawID(id)) {
            saws.push_back(obj);
            if (gCfg.hideHaz) obj->m_isHide = true;
        } else if (isOrbID(id)) {
            orbs.push_back(obj);
            if (gCfg.hideOrb) obj->m_isHide = true;
        } else if (isPadID(id)) {
            pads.push_back(obj);
            if (gCfg.hidePad) obj->m_isHide = true;
        } else if (isPortalID(id)) {
            portals.push_back(obj);
            if (gCfg.hidePrt) obj->m_isHide = true;
        } else if (t == GameObjectType::Hazard) {
            spikes.push_back(obj);
            if (gCfg.hideHaz) obj->m_isHide = true;
        } else if (t == GameObjectType::Slope) {
            slopes.push_back(obj);
            if (gCfg.hideSlp) obj->m_isHide = true;
        } else if (t == GameObjectType::Solid) {
            solids.push_back(obj);
            int gx = static_cast<int>(std::round((p.x - 15.0f) / CELL));
            int gy = static_cast<int>(std::round((p.y - 15.0f) / CELL));
            if (solidSet.insert(cellKey(gx, gy)).second) {
                solidCells.push_back({gx, gy, gx * CELL + 15.0f, gy * CELL + 15.0f});
            }
            if (gCfg.hideBlk) obj->m_isHide = true;
        }
    }

    const auto& th = THEMES[vclamp(gCfg.themeIdx, 0, THEME_COUNT - 1)];
    const auto mode = static_cast<DecoMode>(gCfg.mode);
    const bool isPolos    = (mode == DecoMode::Polos);
    const bool is3DMode   = (mode == DecoMode::Mode3D) || gCfg.do3D;
    const bool isCoral    = (mode == DecoMode::Coral);
    const bool isReef     = (mode == DecoMode::Reef);
    const bool isAnathema = (mode == DecoMode::Anathema);
    const bool isBHole    = (mode == DecoMode::BlackHole) || gCfg.doBHole;
    const bool isFish     = (mode == DecoMode::Fish) || gCfg.doFish;

    Builder b;
    b.limit     = gCfg.objLimit;
    b.zLayer    = zLayerValue(gCfg.zLayerIdx);
    b.elayer    = 0;
    b.col       = resolveColors(gCfg.themeIdx, gCfg.mode, gCfg.paletteIdx);
    b.glowScale = 0.7f + gCfg.glowLevel * 0.45f;

    float glowAlpha = vclamp(0.14f + gCfg.glowLevel * 0.14f, 0.16f, 0.62f);

    // 1. Setup Color Channels immediately + emit Color Triggers for persistence
    float trigX = minX - 150.0f;
    float trigY = maxY + 120.0f;
    auto pushCh = [&](int id, RGB c, float op, bool bl, int row) {
        applyEditorColorAction(lel, id, c, op, bl);
        b.addColorTrigger(id, c, op, bl, trigX, trigY + row * 15.0f);
    };
    if (gCfg.bgOverride) pushCh(1000, b.col.bg, 1.0f, false, 0);
    pushCh(CH_FILL, b.col.fill, isAnathema ? 0.96f : 0.90f, false, 1);
    pushCh(CH_PRIM, b.col.prim, 1.0f, true, 2);
    pushCh(CH_SEC,  b.col.sec,  0.95f, true, 3);
    pushCh(CH_CORE, b.col.core, 1.0f, true, 4);
    pushCh(CH_GLOW, b.col.glow, glowAlpha, true, 5);
    pushCh(CH_DARK, b.col.dark, 0.88f, false, 6);
    pushCh(CH_MC0,  b.col.mc[0], 1.0f, true, 7);
    pushCh(CH_MC1,  b.col.mc[1], 1.0f, true, 8);
    pushCh(CH_MC2,  b.col.mc[2], 1.0f, true, 9);
    pushCh(CH_MC3,  b.col.mc[3], 1.0f, true, 10);
    pushCh(CH_FISH, b.col.sec, 0.95f, true, 11);

    // 2. SOLID BLOCKS: Seamless Continuous Merging!
    if (gCfg.doBlk && !solidCells.empty()) {
        // Group cells by row (gy) to merge horizontal solid fill strips
        std::unordered_map<int, std::vector<int>> rows;
        std::unordered_map<int, std::vector<int>> cols;
        for (const auto& c : solidCells) {
            rows[c.gy].push_back(c.gx);
            cols[c.gx].push_back(c.gy);
        }

        // 2a. Merged contiguous fill bars + 3D extrusion bevels
        for (auto& [gy, xs] : rows) {
            std::sort(xs.begin(), xs.end());
            int i = 0;
            while (i < static_cast<int>(xs.size())) {
                int start = xs[i], end = xs[i];
                while (gCfg.seamless && i + 1 < static_cast<int>(xs.size()) && xs[i + 1] == end + 1) {
                    end = xs[++i];
                }
                float x0 = start * CELL;
                float x1 = (end + 1) * CELL;
                float cy = gy * CELL + 15.0f;
                float cx = (x0 + x1) * 0.5f;
                float w  = x1 - x0;

                // Soft outer ambient backing glow around strip
                if (gCfg.glowLevel >= 2 && b.can()) {
                    b.addRect(cx, cy, w + 10.0f * b.glowScale, CELL + 10.0f * b.glowScale, 0.0f, CH_GLOW, -1, -20);
                }
                // Dark base core fill (single merged rectangle!)
                b.addRect(cx, cy, w + 0.6f, CELL + 0.6f, 0.0f, CH_FILL, 0, 1);

                // 3D depth extrusion panel on exposed bottom/right
                if (is3DMode && b.can(2)) {
                    b.addRect(cx + 6.0f, cy - 6.0f, w, CELL, 0.0f, CH_DARK, -1, -12);
                    if (isAnathema || mode == DecoMode::Mode3D) {
                        b.addRect(cx + 10.0f, cy - 10.0f, w, CELL, 0.0f, CH_DARK, -1, -14);
                    }
                }
                ++i;
            }
        }

        // 2b. Exposed-edge merged continuous borders + NEON GLOW!
        auto emitHorizEdge = [&](bool isTop) {
            int dy = isTop ? 1 : -1;
            for (auto& [gy, xs] : rows) {
                std::vector<int> expX;
                for (int gx : xs) {
                    if (!gCfg.seamless || !solidSet.count(cellKey(gx, gy + dy))) {
                        expX.push_back(gx);
                    }
                }
                if (expX.empty()) continue;
                int i = 0;
                while (i < static_cast<int>(expX.size())) {
                    int s = expX[i], e = expX[i];
                    while (gCfg.seamless && i + 1 < static_cast<int>(expX.size()) && expX[i + 1] == e + 1) {
                        e = expX[++i];
                    }
                    float x0 = s * CELL;
                    float x1 = (e + 1) * CELL;
                    float y  = (gy + (isTop ? 1 : 0)) * CELL;
                    int chG = b.pickAccent((x0 + x1) * 0.5f, y, false);
                    b.addGlowLine(x0, y, x1, y, isAnathema ? 2.8f : 3.2f, CH_CORE, chG, 0, 18);

                    // Top edge surface details (Coral / Reef / Royal / Temple / Grass)
                    if (isTop && !isPolos && gCfg.detail >= 1) {
                        for (float px = x0 + 18.0f; px < x1 - 8.0f && b.can(3); px += (gCfg.detail >= 3 ? 42.0f : 72.0f)) {
                            int chA = b.pickAccent(px, y, true);
                            if (isCoral) {
                                b.addCoralBranch(px, y, 75.0f + ((static_cast<int>(px) % 3) * 15.0f), 16.0f, chA, 0, 12);
                            } else if (isReef) {
                                b.addLine(px, y, px + 4.0f, y + 12.0f, 2.2f, chA, 0, 11);
                                b.addLine(px + 4.0f, y + 12.0f, px - 2.0f, y + 24.0f, 1.8f, CH_CORE, 0, 12);
                            } else if (th.pattern == 5 && (mode == DecoMode::Theme)) {
                                // Royal / Temple crown trim like screenshot 1
                                b.addLine(px - 6.0f, y, px - 6.0f, y + 7.0f, 1.8f, chA, 0, 13);
                                b.addLine(px, y, px, y + 10.0f, 1.8f, CH_CORE, 0, 13);
                                b.addLine(px + 6.0f, y, px + 6.0f, y + 7.0f, 1.8f, chA, 0, 13);
                            } else if (b.col.multi && gCfg.detail >= 2) {
                                b.addRect(px, y + 8.0f, 3.0f, 3.0f, 45.0f, chA, 0, 14);
                            }
                        }
                    }
                    ++i;
                }
            }
        };

        auto emitVertEdge = [&](bool isRight) {
            int dx = isRight ? 1 : -1;
            for (auto& [gx, ys] : cols) {
                std::sort(ys.begin(), ys.end());
                std::vector<int> expY;
                for (int gy : ys) {
                    if (!gCfg.seamless || !solidSet.count(cellKey(gx + dx, gy))) {
                        expY.push_back(gy);
                    }
                }
                if (expY.empty()) continue;
                int i = 0;
                while (i < static_cast<int>(expY.size())) {
                    int s = expY[i], e = expY[i];
                    while (gCfg.seamless && i + 1 < static_cast<int>(expY.size()) && expY[i + 1] == e + 1) {
                        e = expY[++i];
                    }
                    float x  = (gx + (isRight ? 1 : 0)) * CELL;
                    float y0 = s * CELL;
                    float y1 = (e + 1) * CELL;
                    int chG = b.pickAccent(x, (y0 + y1) * 0.5f, false);
                    b.addGlowLine(x, y0, x, y1, isAnathema ? 2.8f : 3.2f, CH_CORE, chG, 0, 18);
                    ++i;
                }
            }
        };

        emitHorizEdge(true);
        emitHorizEdge(false);
        emitVertEdge(false);
        emitVertEdge(true);

        // 2c. Continuous world-space interior patterns (flows seamlessly across blocks!)
        if (!isPolos && gCfg.detail >= 1) {
            // Horizontal continuous wave/circuit/frame lines spanning entire merged rows
            for (auto& [gy, xs] : rows) {
                int i = 0;
                while (i < static_cast<int>(xs.size())) {
                    int s = xs[i], e = xs[i];
                    while (i + 1 < static_cast<int>(xs.size()) && xs[i + 1] == e + 1) {
                        e = xs[++i];
                    }
                    float x0 = s * CELL + 4.0f;
                    float x1 = (e + 1) * CELL - 4.0f;
                    float cy = gy * CELL + 15.0f;
                    int chP = b.pickAccent((x0 + x1) * 0.5f, cy, false);
                    int chS = b.pickAccent((x0 + x1) * 0.5f, cy, true);

                    if (isAnathema) {
                        // Continuous dark structural steel trusses across merged interior
                        b.addLine(x0, cy + 7.0f, x1, cy + 7.0f, 2.0f, chS, 0, 6);
                        b.addLine(x0, cy - 7.0f, x1, cy - 7.0f, 2.0f, chS, 0, 6);
                        for (float px = x0 + 14.0f; px < x1 - 12.0f && b.can(); px += 38.0f) {
                            b.addLine(px, cy - 11.0f, px + 14.0f, cy + 11.0f, 1.8f, chP, 0, 7);
                        }
                    } else if (th.pattern == 6) {
                        // Seamless flowing PCB circuit bus across blocks!
                        float offset = ((gy % 2 == 0) ? -5.0f : 5.0f);
                        b.addLine(x0, cy + offset, x1, cy + offset, 2.0f, chP, 0, 6);
                        for (float px = x0 + 16.0f; px < x1 - 14.0f && b.can(2); px += 46.0f) {
                            b.addLine(px, cy + offset, px + 10.0f, cy - offset, 2.0f, chS, 0, 7);
                            b.addRect(px + 10.0f, cy - offset, 4.5f, 4.5f, 45.0f, CH_CORE, 0, 8);
                        }
                    } else if (th.pattern == 8 || b.col.multi) {
                        // Continuous neon diagonal cyber slashes (like 17 Neon & rainbow photo!)
                        float step = (gCfg.detail >= 3) ? 18.0f : 28.0f;
                        for (float px = x0; px < x1 - 4.0f && b.can(); px += step) {
                            float topX = std::min(px + 11.0f, x1);
                            int cSlash = ((static_cast<int>(px / step) & 1) == 0) ? chP : chS;
                            b.addLine(px, cy - 12.0f, topX, cy + 12.0f, 2.6f, cSlash, 0, 6);
                        }
                    } else if (th.pattern == 5) {
                        // Temple / Royal continuous square-in-square pattern (like screenshot 1!)
                        for (float px = x0 + 11.0f; px < x1 - 8.0f && b.can(2); px += 30.0f) {
                            b.addDiamond(px, cy, 8.0f, 8.0f, 2.0f, chP, 0, 6);
                            b.addRect(px, cy, 5.0f, 5.0f, 45.0f, CH_CORE, 0, 7);
                        }
                    } else if (th.pattern == 9 || isReef || isCoral) {
                        // Flowing horizontal caustic wave lines
                        float step = 22.0f;
                        for (float px = x0; px + step <= x1 && b.can(); px += step) {
                            float yA = cy + std::sin(px * 0.08f + gy) * 6.0f;
                            float yB = cy + std::sin((px + step) * 0.08f + gy) * 6.0f;
                            b.addLine(px, yA, px + step, yB, 2.2f, chS, 0, 6);
                        }
                    } else if (th.pattern == 2 || th.pattern == 7) {
                        // Lava / Thunder / Gothic jagged energy line across merged span
                        float step = 26.0f;
                        for (float px = x0; px + step <= x1 && b.can(); px += step) {
                            float yA = cy + (((static_cast<int>(px / step) + gy) % 2 == 0) ? -6.0f : 6.0f);
                            float yB = cy - (yA - cy);
                            b.addLine(px, yA, px + step, yB, 2.0f, chP, 0, 6);
                        }
                    } else {
                        // Continuous diamond / grid lattice
                        b.addLine(x0, cy, x1, cy, 1.5f, chS, 0, 5);
                        for (float px = x0 + 15.0f; px < x1 - 10.0f && b.can(4); px += 36.0f) {
                            b.addDiamond(px, cy, 9.0f, 9.0f, 1.8f, chP, 0, 6);
                        }
                    }
                    ++i;
                }
            }
        }
    }

    // 3. SLOPES: Glowing triangle fill + truss diagonal
    if (gCfg.doSlp) {
        for (auto* obj : slopes) {
            if (!b.can(6)) break;
            CCPoint p = obj->getPosition();
            int chP = b.pickAccent(p.x, p.y, false);
            int chS = b.pickAccent(p.x, p.y, true);
            bool fx = obj->isFlipX();
            bool fy = obj->isFlipY();
            float sx = fx ? -15.0f : 15.0f;
            float sy = fy ? -15.0f : 15.0f;
            float xA = p.x - sx, yA = p.y - sy;
            float xB = p.x + sx, yB = p.y - sy;
            float xC = p.x - sx, yC = p.y + sy;
            b.addGlowLine(xB, yB, xC, yC, 3.0f, CH_CORE, chP, 0, 18);
            b.addLine(xA, yA, xB, yB, 2.4f, chS, 0, 15);
            b.addLine(xA, yA, xC, yC, 2.4f, chS, 0, 15);
            b.addLine((xA + xB) * 0.5f, (yA + yB) * 0.5f, (xA + xC) * 0.5f, (yA + yC) * 0.5f, 1.8f, chP, 0, 12);
        }
    }

    // 4. SPIKES: Multi-layered glowing triangle + diamond core
    if (gCfg.doSpk) {
        for (auto* obj : spikes) {
            if (!b.can(8)) break;
            CCPoint p = obj->getPosition();
            float r = obj->getRotation();
            float rad = -r * (PI / 180.0f);
            float cs = std::cos(rad), sn = std::sin(rad);
            auto rotPt = [&](float lx, float ly) -> CCPoint {
                return ccp(p.x + lx * cs - ly * sn, p.y + lx * sn + ly * cs);
            };
            CCPoint tip = rotPt(0.0f, 15.0f);
            CCPoint bl  = rotPt(-13.5f, -14.0f);
            CCPoint br  = rotPt(13.5f, -14.0f);
            int chP = b.pickAccent(p.x, p.y, false);
            int chS = b.pickAccent(p.x, p.y, true);
            b.addGlowLine(bl.x, bl.y, tip.x, tip.y, 2.6f, CH_CORE, chP, 0, 22);
            b.addGlowLine(br.x, br.y, tip.x, tip.y, 2.6f, CH_CORE, chP, 0, 22);
            b.addLine(bl.x, bl.y, br.x, br.y, 2.0f, chS, 0, 20);
            CCPoint cMid = rotPt(0.0f, -3.5f);
            b.addDiamond(cMid.x, cMid.y, 5.2f, 7.2f, 1.8f, chS, 0, 21);
        }
    }

    // 5. SAWBLADES: Concentric neon rings + teeth + Rotate Trigger!
    if (gCfg.doSaw) {
        for (auto* obj : saws) {
            if (!b.can(20)) break;
            CCPoint p = obj->getPosition();
            float rad = 28.0f * vclamp(obj->getScale(), 0.4f, 2.5f);
            int chP = b.pickAccent(p.x, p.y, false);
            int chS = b.pickAccent(p.x, p.y, true);
            int sawGrp = (gCfg.rotSaws && b.nextGrp < 980) ? b.nextGrp++ : 0;
            int ctrGrp = (sawGrp > 0 && b.nextGrp < 980) ? b.nextGrp++ : 0;

            b.addRect(p.x, p.y, rad * 0.45f, rad * 0.45f, 45.0f, CH_DARK, 0, 14, ctrGrp);
            if (sawGrp > 0) {
                b.addRect(p.x, p.y, rad * 0.25f, rad * 0.25f, 0.0f, CH_CORE, 0, 16, sawGrp);
            }
            b.addRing(p.x, p.y, rad * 0.85f, rad * 0.85f, 0.0f, 3.2f, 12, chP, 0, 15, sawGrp);
            b.addRing(p.x, p.y, rad * 0.56f, rad * 0.56f, 0.0f, 2.4f, 10, chS, 0, 16, sawGrp);
            int teeth = (gCfg.detail >= 2) ? 8 : 6;
            for (int t = 0; t < teeth && b.can(); ++t) {
                float a = (2.0f * PI * t) / teeth;
                float tx = p.x + std::cos(a) * rad * 1.05f;
                float ty = p.y + std::sin(a) * rad * 1.05f;
                float ix = p.x + std::cos(a) * rad * 0.35f;
                float iy = p.y + std::sin(a) * rad * 0.35f;
                b.addLine(ix, iy, tx, ty, 3.0f, CH_CORE, 0, 17, sawGrp);
            }
            if (sawGrp > 0 && ctrGrp > 0) {
                b.addRotateTrigger(sawGrp, ctrGrp, minX - 90.0f, p.y);
            }
        }
    }

    // 6. ORBS: Glowing double rings + diamond aura
    if (gCfg.doOrb) {
        for (auto* obj : orbs) {
            if (!b.can(12)) break;
            CCPoint p = obj->getPosition();
            int chP = b.pickAccent(p.x, p.y, false);
            int chS = b.pickAccent(p.x, p.y, true);
            b.addRing(p.x, p.y, 19.0f, 19.0f, 0.0f, 2.2f, 10, chP, 0, 19);
            b.addDiamond(p.x, p.y, 24.0f, 24.0f, 1.8f, chS, 0, 18);
            if (gCfg.glowLevel >= 2 && b.can()) {
                b.addRect(p.x, p.y, 44.0f, 44.0f, 45.0f, CH_GLOW, -1, 10);
            }
        }
    }

    // 7. PADS: Glowing launch strip + floating sparks
    if (gCfg.doPad) {
        for (auto* obj : pads) {
            if (!b.can(6)) break;
            CCPoint p = obj->getPosition();
            int chP = b.pickAccent(p.x, p.y, false);
            b.addGlowLine(p.x - 16.0f, p.y - 10.0f, p.x + 16.0f, p.y - 10.0f, 4.0f, CH_CORE, chP, 0, 20);
            b.addRect(p.x - 7.0f, p.y + 4.0f, 3.8f, 3.8f, 45.0f, chP, 0, 21);
            b.addRect(p.x + 7.0f, p.y + 8.0f, 3.8f, 3.8f, 45.0f, CH_CORE, 0, 21);
        }
    }

    // 8. PORTALS: Tall neon energy ring frame
    if (gCfg.doPrt) {
        for (auto* obj : portals) {
            if (!b.can(12)) break;
            CCPoint p = obj->getPosition();
            int chP = b.pickAccent(p.x, p.y, false);
            b.addRing(p.x, p.y, 16.0f, 42.0f, 0.0f, 3.2f, 12, chP, 0, 19);
            b.addRing(p.x, p.y, 11.0f, 35.0f, 0.0f, 1.8f, 10, CH_CORE, 0, 20);
        }
    }

    // 9. BLACKHOLE: Iconic core sphere + concentric halos + tilted accretion rings (like screenshot 7!)
    if (isBHole && b.can(40)) {
        float span = std::max(300.0f, maxX - minX);
        int bhCount = (span > 1600.0f) ? 2 : 1;
        for (int i = 0; i < bhCount && b.can(38); ++i) {
            float bx = minX + span * ((i + 0.5f) / bhCount);
            float by = (minY + maxY) * 0.5f + 55.0f;
            float r = 74.0f;
            // Pure black center event horizon sphere (approximated with rotated squares)
            b.addRect(bx, by, r * 1.48f, r * 1.48f, 0.0f, CH_DARK, -2, -30);
            b.addRect(bx, by, r * 1.48f, r * 1.48f, 45.0f, CH_DARK, -2, -30);
            // Outer glowing concentric halos
            b.addRing(bx, by, r * 1.15f, r * 1.15f, 0.0f, 4.5f, 18, CH_GLOW, -2, -25);
            b.addRing(bx, by, r * 1.04f, r * 1.04f, 0.0f, 3.0f, 18, CH_PRIM, -2, -22);
            b.addRing(bx, by, r * 1.38f, r * 1.38f, 0.0f, 2.2f, 16, CH_SEC,  -2, -24);
            // Tilted elliptical accretion disks (signature look!)
            b.addRing(bx, by, r * 2.15f, r * 0.42f, 12.0f, 5.5f, 20, CH_GLOW, -2, -20);
            b.addRing(bx, by, r * 2.05f, r * 0.36f, 12.0f, 3.0f, 20, CH_CORE, -2, -18);
            b.addRing(bx, by, r * 1.82f, r * 0.28f, 12.0f, 2.2f, 18, CH_PRIM, -2, -19);
        }
    }

    // 10. FISH SCHOOLS & REEF KELP (restored!)
    if ((isFish || isReef) && b.can(20)) {
        float span = std::max(240.0f, maxX - minX);
        int count = vclamp(static_cast<int>(span / 180.0f), 3, 12);
        for (int i = 0; i < count && b.can(7); ++i) {
            float fx = minX + 60.0f + (span - 90.0f) * (i / static_cast<float>(std::max(1, count - 1)));
            float fy = minY + 45.0f + ((i * 67) % std::max(90, static_cast<int>(maxY - minY + 60)));
            int chB = b.pickAccent(fx, fy, (i % 2) == 0);
            int chF = b.pickAccent(fx, fy, (i % 2) == 1);
            b.addFish(fx, fy, 11.0f + (i % 3) * 3.5f, (i % 2 == 0) ? 1 : -1, chB, chF, -1, -8);
            if (isReef && b.can(3)) {
                b.addRect(fx + 14.0f, fy + 16.0f, 3.5f, 3.5f, 45.0f, CH_CORE, -1, -7);
                b.addRect(fx + 10.0f, fy + 28.0f, 2.6f, 2.6f, 45.0f, CH_SEC, -1, -7);
            }
        }
    }

    // 11. MULTICOLOR AIR BEAMS, GLOWING DIAMONDS & PIXEL SPARKLES (matches screenshot 8!)
    if ((gCfg.doFX || gCfg.airBeams || b.col.multi) && b.can(16)) {
        float span = std::max(240.0f, maxX - minX);
        float height = std::max(240.0f, maxY - minY + 200.0f);
        float midY = (minY + maxY) * 0.5f;

        if (gCfg.airBeams) {
            int rays = vclamp(static_cast<int>(span / 120.0f), 3, 14);
            for (int i = 0; i < rays && b.can(2); ++i) {
                float rx = minX + (span * i) / std::max(1, rays - 1);
                int chR = b.pickAccent(rx, midY, (i & 1) != 0);
                b.addRect(rx, midY, 10.0f + gCfg.glowLevel * 3.0f, height, 0.0f, CH_GLOW, -3, -40);
                b.addLine(rx, minY - 90.0f, rx, maxY + 120.0f, 2.0f, chR, -3, -38);
            }
        }

        int decoCount = vclamp(static_cast<int>(span / 85.0f), 4, 24);
        for (int i = 0; i < decoCount && b.can(5); ++i) {
            float dx = minX + (span * i) / std::max(1, decoCount - 1) + ((i % 3) - 1) * 18.0f;
            float dy = minY + ((i * 73) % std::max(120, static_cast<int>(maxY - minY + 110)));
            int chD = b.pickAccent(dx, dy, (i % 2) == 1);
            if (b.col.multi || i % 2 == 0) {
                b.addDiamond(dx, dy, 12.0f, 20.0f, 2.0f, chD, -2, -16);
                b.addRect(dx + 14.0f, dy + 10.0f, 4.5f, 4.5f, 0.0f, chD, -2, -15);
            } else {
                b.addRect(dx, dy, 4.2f, 4.2f, 45.0f, CH_CORE, -2, -15);
            }
        }
    }

    std::string data = b.out.str();
    if (!data.empty()) {
        lel->createObjectsFromString(data, true, true);
    }
    if (ui) ui->updateButtons();
    return b.used;
}

// =========================================================================
// Safe CCDrawNode Vector Helpers (compatible with Cocos2d-x 2.2)
// =========================================================================

static void dnRect(CCDrawNode* dn, float x, float y, float w, float h, ccColor4F fill, float bw = 0.0f, ccColor4F border = ccc4f(0, 0, 0, 0)) {
    CCPoint v[4] = {
        ccp(x, y), ccp(x + w, y), ccp(x + w, y + h), ccp(x, y + h)
    };
    dn->drawPolygon(v, 4, fill, bw, border);
}

static void dnDiamond(CCDrawNode* dn, float cx, float cy, float rx, float ry, ccColor4F fill, float bw, ccColor4F border) {
    CCPoint v[4] = {
        ccp(cx, cy + ry), ccp(cx + rx, cy), ccp(cx, cy - ry), ccp(cx - rx, cy)
    };
    dn->drawPolygon(v, 4, fill, bw, border);
}

static void dnEllipseRing(CCDrawNode* dn, float cx, float cy, float rx, float ry, float tiltDeg, float thick, int segs, ccColor4F col) {
    float tilt = tiltDeg * (PI / 180.0f);
    float ct = std::cos(tilt), st = std::sin(tilt);
    for (int i = 0; i < segs; ++i) {
        float a0 = (2.0f * PI * i) / segs;
        float a1 = (2.0f * PI * (i + 1)) / segs;
        float lx0 = std::cos(a0) * rx, ly0 = std::sin(a0) * ry;
        float lx1 = std::cos(a1) * rx, ly1 = std::sin(a1) * ry;
        dn->drawSegment(
            ccp(cx + lx0 * ct - ly0 * st, cy + lx0 * st + ly0 * ct),
            ccp(cx + lx1 * ct - ly1 * st, cy + lx1 * st + ly1 * ct),
            thick, col
        );
    }
}

// Accurate continuous preview matching real output!
static void drawAccuratePreview(CCDrawNode* dn, float ox, float oy, float w, float h, int themeIdx, int mode, int palIdx, bool detailed) {
    const auto& th = THEMES[vclamp(themeIdx, 0, THEME_COUNT - 1)];
    ActiveColors ac = resolveColors(themeIdx, mode, palIdx);
    const auto dm = static_cast<DecoMode>(mode);
    bool isPolos = (dm == DecoMode::Polos);
    bool isCoral = (dm == DecoMode::Coral);
    bool isReef  = (dm == DecoMode::Reef);
    bool isAna   = (dm == DecoMode::Anathema);
    bool isBH    = (dm == DecoMode::BlackHole) || (detailed && gCfg.doBHole);
    bool isFish  = (dm == DecoMode::Fish) || (detailed && gCfg.doFish);
    bool is3D    = (dm == DecoMode::Mode3D) || (detailed && gCfg.do3D);

    // BG box + accent border
    dnRect(dn, ox, oy, w, h, toC4F(ac.bg, 1.0f), 1.0f, toC4F(ac.prim, 0.55f));

    // Ambient air rays if detailed & multicolor/FX
    if (detailed && (gCfg.airBeams || ac.multi)) {
        for (int i = 0; i < 6; ++i) {
            float rx = ox + w * (0.12f + i * 0.15f);
            RGB rc = ac.multi ? ac.mc[i & 3] : ac.glow;
            dn->drawSegment(ccp(rx, oy + 2.0f), ccp(rx, oy + h - 2.0f), 2.5f, toC4F(rc, 0.18f));
        }
    }

    // Connected multi-block strip (NO internal cell borders!)
    float bx = ox + w * 0.08f;
    float by = oy + h * 0.18f;
    float bw = detailed ? w * 0.58f : w * 0.84f;
    float bh = h * (detailed ? 0.34f : 0.42f);

    float gThick = detailed ? (1.6f + gCfg.glowLevel * 0.9f) : 1.4f;

    // 3D shadow panel behind connected strip
    if (is3D) {
        dnRect(dn, bx + 4.0f, by - 4.0f, bw, bh, toC4F({3, 2, 8}, 0.82f), 0.0f);
    }

    // Soft outer glow halo around entire merged strip
    dnRect(dn, bx - gThick, by - gThick, bw + gThick * 2.0f, bh + gThick * 2.0f, toC4F(ac.glow, 0.24f), 0.0f);
    // Dark continuous fill (seamless!)
    dnRect(dn, bx, by, bw, bh, toC4F(ac.fill, 0.95f), 0.0f);

    // Continuous flowing interior pattern
    if (!isPolos) {
        int pat = th.pattern;
        if (isAna) {
            dn->drawSegment(ccp(bx + 2, by + bh * 0.3f), ccp(bx + bw - 2, by + bh * 0.3f), 0.8f, toC4F(ac.sec, 0.65f));
            dn->drawSegment(ccp(bx + 2, by + bh * 0.7f), ccp(bx + bw - 2, by + bh * 0.7f), 0.8f, toC4F(ac.sec, 0.65f));
            for (float px = bx + 6; px < bx + bw - 8; px += 12) {
                dn->drawSegment(ccp(px, by + 2), ccp(px + 6, by + bh - 2), 0.8f, toC4F(ac.prim, 0.6f));
            }
        } else if (pat == 6) {
            float yMid = by + bh * 0.5f;
            dn->drawSegment(ccp(bx + 2, yMid + 3), ccp(bx + bw - 2, yMid + 3), 0.9f, toC4F(ac.prim, 0.9f));
            for (float px = bx + 8; px < bx + bw - 10; px += 16) {
                dn->drawSegment(ccp(px, yMid + 3), ccp(px + 5, yMid - 3), 0.9f, toC4F(ac.sec, 0.9f));
                dnDiamond(dn, px + 5, yMid - 3, 2.0f, 2.0f, toC4F(ac.core, 1.0f), 0.0f, toC4F(ac.core, 0));
            }
        } else if (pat == 8 || ac.multi) {
            float step = detailed ? 9.0f : 7.0f;
            int idx = 0;
            for (float px = bx + 3; px < bx + bw - 6; px += step, ++idx) {
                RGB sc = ac.multi ? ac.mc[idx & 3] : ((idx & 1) ? ac.sec : ac.prim);
                dn->drawSegment(ccp(px, by + 2), ccp(std::min(px + 5.0f, bx + bw - 2), by + bh - 2), 1.1f, toC4F(sc, 0.92f));
            }
        } else if (pat == 5) {
            for (float px = bx + 8; px < bx + bw - 6; px += 13) {
                dnDiamond(dn, px, by + bh * 0.5f, 3.2f, 3.2f, toC4F({0, 0, 0}, 0), 0.8f, toC4F(ac.prim, 0.9f));
                dnRect(dn, px - 1.2f, by + bh * 0.5f - 1.2f, 2.4f, 2.4f, toC4F(ac.core, 1.0f));
            }
        } else if (pat == 9 || isReef || isCoral) {
            float step = 7.0f;
            for (float px = bx + 2; px + step < bx + bw - 2; px += step) {
                float y0 = by + bh * 0.5f + std::sin(px * 0.25f) * bh * 0.22f;
                float y1 = by + bh * 0.5f + std::sin((px + step) * 0.25f) * bh * 0.22f;
                dn->drawSegment(ccp(px, y0), ccp(px + step, y1), 0.9f, toC4F(ac.sec, 0.9f));
            }
        } else {
            dn->drawSegment(ccp(bx + 2, by + bh * 0.5f), ccp(bx + bw - 2, by + bh * 0.5f), 0.6f, toC4F(ac.sec, 0.5f));
            for (float px = bx + 9; px < bx + bw - 6; px += 14) {
                dnDiamond(dn, px, by + bh * 0.5f, 3.4f, 3.4f, toC4F({0, 0, 0}, 0), 0.7f, toC4F(ac.prim, 0.9f));
            }
        }
    }

    // Continuous outer neon rim around merged strip (zero internal boxes!)
    RGB edgeL = ac.multi ? ac.mc[0] : ac.prim;
    RGB edgeR = ac.multi ? ac.mc[3] : ac.prim;
    dn->drawSegment(ccp(bx, by + bh), ccp(bx + bw * 0.5f, by + bh), 1.3f, toC4F(edgeL, 1.0f));
    dn->drawSegment(ccp(bx + bw * 0.5f, by + bh), ccp(bx + bw, by + bh), 1.3f, toC4F(edgeR, 1.0f));
    dn->drawSegment(ccp(bx, by), ccp(bx + bw, by), 1.1f, toC4F(ac.prim, 0.95f));
    dn->drawSegment(ccp(bx, by), ccp(bx, by + bh), 1.1f, toC4F(edgeL, 1.0f));
    dn->drawSegment(ccp(bx + bw, by), ccp(bx + bw, by + bh), 1.1f, toC4F(edgeR, 1.0f));
    // Thin white neon core top line
    dn->drawSegment(ccp(bx, by + bh), ccp(bx + bw, by + bh), 0.5f, toC4F(ac.core, 0.95f));

    // Top details for Coral / Reef / Royal
    if (isCoral) {
        for (float px = bx + 10; px < bx + bw - 8; px += 18) {
            dn->drawSegment(ccp(px, by + bh), ccp(px + 2, by + bh + 7), 1.0f, toC4F(ac.prim, 0.95f));
            dn->drawSegment(ccp(px + 1, by + bh + 4), ccp(px - 3, by + bh + 8), 0.8f, toC4F(ac.sec, 0.95f));
        }
    } else if (isReef) {
        for (float px = bx + 8; px < bx + bw - 8; px += 16) {
            dn->drawSegment(ccp(px, by + bh), ccp(px + 2, by + bh + 5), 0.9f, toC4F(ac.sec, 0.9f));
            dn->drawSegment(ccp(px + 2, by + bh + 5), ccp(px - 1, by + bh + 10), 0.8f, toC4F(ac.prim, 0.9f));
        }
    }

    // Extra elements on the main large preview!
    if (detailed) {
        // Spike on block edge
        float sx = bx + bw * 0.28f;
        CCPoint sp[3] = { ccp(sx - 7, by + bh), ccp(sx + 7, by + bh), ccp(sx, by + bh + 14) };
        dn->drawPolygon(sp, 3, toC4F(ac.fill, 0.9f), 1.1f, toC4F(ac.multi ? ac.mc[1] : ac.prim, 1.0f));
        dnDiamond(dn, sx, by + bh + 5.0f, 2.0f, 3.0f, toC4F(ac.core, 0.9f), 0.0f, toC4F(ac.core, 0));

        // Glowing sawblade on right
        float sawX = ox + w * 0.82f;
        float sawY = oy + h * 0.34f;
        dnEllipseRing(dn, sawX, sawY, 12.0f, 12.0f, 0.0f, 1.8f, 12, toC4F(ac.glow, 0.35f));
        dnEllipseRing(dn, sawX, sawY, 10.0f, 10.0f, 0.0f, 1.1f, 12, toC4F(ac.multi ? ac.mc[2] : ac.prim, 1.0f));
        dnEllipseRing(dn, sawX, sawY, 5.5f, 5.5f, 0.0f, 0.9f, 10, toC4F(ac.sec, 1.0f));

        // Blackhole preview in sky
        if (isBH) {
            float bhx = ox + w * 0.56f;
            float bhy = oy + h * 0.72f;
            dnEllipseRing(dn, bhx, bhy, 11.5f, 11.5f, 0.0f, 1.4f, 14, toC4F(ac.glow, 0.65f));
            dn->drawDot(ccp(bhx, bhy), 9.5f, toC4F({2, 1, 4}, 1.0f));
            dnEllipseRing(dn, bhx, bhy, 21.0f, 4.2f, 12.0f, 1.2f, 16, toC4F(ac.prim, 0.95f));
            dnEllipseRing(dn, bhx, bhy, 18.0f, 3.2f, 12.0f, 0.6f, 16, toC4F(ac.core, 0.9f));
        }

        // Swimming fish preview
        if (isFish || isReef) {
            float fx = ox + w * 0.74f;
            float fy = oy + h * 0.74f;
            dnDiamond(dn, fx, fy, 6.0f, 3.5f, toC4F(ac.sec, 0.95f), 0.7f, toC4F(ac.core, 0.9f));
            dn->drawSegment(ccp(fx - 5.5f, fy), ccp(fx - 10.0f, fy + 3.5f), 0.9f, toC4F(ac.prim, 0.95f));
            dn->drawSegment(ccp(fx - 5.5f, fy), ccp(fx - 10.0f, fy - 3.5f), 0.9f, toC4F(ac.prim, 0.95f));
        }

        // Rainbow diamond sparkles
        if (ac.multi) {
            dnDiamond(dn, ox + w * 0.16f, oy + h * 0.76f, 3.8f, 6.5f, toC4F({0, 0, 0}, 0), 0.8f, toC4F(ac.mc[1], 0.95f));
            dnDiamond(dn, ox + w * 0.30f, oy + h * 0.82f, 3.0f, 5.2f, toC4F({0, 0, 0}, 0), 0.8f, toC4F(ac.mc[3], 0.95f));
        }
    }
}

// =========================================================================
// Futuristic 4-Tab Popup UI (CCLayerColor base -> safe on ALL Geode versions)
// =========================================================================

class VoxPopup : public CCLayerColor {
private:
    int m_tab = 0; // 0=Deco, 1=Object Limit, 2=Color, 3=Settings
    CCLayer* m_content = nullptr;
    CCDrawNode* m_frameDN = nullptr;
    CCLabelBMFont* m_statusLbl = nullptr;
    std::vector<CCMenu*> m_menus;
    float m_pw = 470.0f;
    float m_ph = 278.0f;
    float m_px = 0.0f;
    float m_py = 0.0f;

    CCMenu* makeMenu() {
        auto* m = CCMenu::create();
        m->setPosition(ccp(0, 0));
        m_menus.push_back(m);
        return m;
    }

    CCMenuItemSpriteExtra* makeBtn(const char* text, float x, float y, float w, float h,
                                   RGB bg, RGB border, RGB txtCol, float fScale,
                                   SEL_MenuHandler cb, int tag = 0) {
        auto* root = CCNode::create();
        root->setContentSize(CCSizeMake(w, h));
        root->setAnchorPoint(ccp(0.5f, 0.5f));

        auto* dn = CCDrawNode::create();
        dnRect(dn, 0, 0, w, h, toC4F(bg, 0.95f), 1.2f, toC4F(border, 0.95f));
        // Subtle top futuristic highlight line
        dn->drawSegment(ccp(2, h - 1.5f), ccp(w - 2, h - 1.5f), 0.5f, toC4F(brighten(border, 1.35f), 0.55f));
        root->addChild(dn);

        auto* lbl = CCLabelBMFont::create(text, "bigFont.fnt");
        lbl->setPosition(ccp(w * 0.5f, h * 0.5f + 0.5f));
        lbl->setColor(toC3(txtCol));
        float maxW = w - 8.0f;
        lbl->setScale(fScale);
        if (lbl->getScaledContentSize().width > maxW) {
            lbl->setScale(fScale * (maxW / lbl->getScaledContentSize().width));
        }
        root->addChild(lbl);

        auto* item = CCMenuItemSpriteExtra::create(root, this, cb);
        item->setPosition(ccp(x, y));
        item->setTag(tag);
        return item;
    }

    void addLbl(CCNode* parent, const char* txt, float x, float y, float sc, RGB col, CCPoint anchor = ccp(0.5f, 0.5f)) {
        auto* l = CCLabelBMFont::create(txt, "bigFont.fnt");
        l->setPosition(ccp(x, y));
        l->setAnchorPoint(anchor);
        l->setScale(sc);
        l->setColor(toC3(col));
        parent->addChild(l);
    }

    void refreshStatus() {
        if (!m_statusLbl) return;
        const auto& th = THEMES[vclamp(gCfg.themeIdx, 0, THEME_COUNT - 1)];
        std::string s = std::to_string(gCfg.themeIdx + 1) + " " + th.name
                      + " | " + MODE_NAMES[vclamp(gCfg.mode, 0, MODE_COUNT - 1)]
                      + " | " + std::to_string(gCfg.objLimit)
                      + (gCfg.doMulti || gCfg.paletteIdx == 1 ? " | MULTI" : "");
        m_statusLbl->setString(s.c_str());
    }

    void syncPriorities() {
        auto* td = CCDirector::sharedDirector()->getTouchDispatcher();
        if (!td) return;
        td->setPriority(-450, this);
        for (auto* m : m_menus) {
            if (m) td->setPriority(-500, m);
        }
    }

    void rebuild() {
        m_menus.clear();
        if (m_content) {
            m_content->removeFromParentAndCleanup(true);
            m_content = nullptr;
        }
        m_content = CCLayer::create();
        this->addChild(m_content, 5);

        ActiveColors ac = resolveColors(gCfg.themeIdx, gCfg.mode, gCfg.paletteIdx);

        // Panel backdrop + futuristic double glowing frame
        auto* bgDN = CCDrawNode::create();
        dnRect(bgDN, m_px - 3, m_py - 3, m_pw + 6, m_ph + 6, toC4F(ac.prim, 0.16f), 0.0f);
        dnRect(bgDN, m_px, m_py, m_pw, m_ph, toC4F({9, 10, 20}, 0.96f), 1.6f, toC4F(ac.prim, 0.92f));
        // Header neon strip
        dnRect(bgDN, m_px + 2, m_py + m_ph - 29, m_pw - 4, 27, toC4F({18, 12, 34}, 0.95f), 0.0f);
        bgDN->drawSegment(ccp(m_px + 4, m_py + m_ph - 29), ccp(m_px + m_pw - 4, m_py + m_ph - 29), 1.2f, toC4F(ac.sec, 0.85f));
        // Footer divider
        bgDN->drawSegment(ccp(m_px + 8, m_py + 33), ccp(m_px + m_pw - 8, m_py + 33), 0.8f, toC4F(ac.prim, 0.45f));
        m_content->addChild(bgDN);

        // Title + Close + Language toggle
        addLbl(m_content, "VOX AUTO DECO v10.0", m_px + m_pw * 0.5f, m_py + m_ph - 15, 0.52f, {255, 215, 70});

        auto* headerMenu = makeMenu();
        headerMenu->addChild(makeBtn("X", m_px + m_pw - 18, m_py + m_ph - 15, 24, 20,
                                     {65, 16, 30}, {255, 70, 110}, {255, 220, 230}, 0.42f,
                                     menu_selector(VoxPopup::onClose)));
        headerMenu->addChild(makeBtn(LANG_CODES[vclamp(gCfg.lang, 0, 3)], m_px + 28, m_py + m_ph - 15, 36, 18,
                                     {20, 24, 48}, ac.sec, {220, 245, 255}, 0.34f,
                                     menu_selector(VoxPopup::onLangCycle)));
        m_content->addChild(headerMenu);

        // 4 Separate Futuristic Tabs: Deco | Object Limit | Color | Settings
        auto* tabMenu = makeMenu();
        float tabY = m_py + m_ph - 44;
        float tabGap = 6.0f;
        float tabW = (m_pw - 24.0f - tabGap * 3.0f) / 4.0f;
        for (int i = 0; i < 4; ++i) {
            bool active = (m_tab == i);
            float tx = m_px + 12.0f + tabW * 0.5f + i * (tabW + tabGap);
            RGB tBg = active ? mixRGB(ac.prim, {22, 16, 40}, 0.60f) : RGB{18, 18, 32};
            RGB tBd = active ? ac.core : ac.prim;
            RGB tTx = active ? RGB{255, 255, 255} : RGB{165, 175, 205};
            tabMenu->addChild(makeBtn(tr(i), tx, tabY, tabW, 21, tBg, tBd, tTx, 0.34f,
                                      menu_selector(VoxPopup::onSelectTab), i));
        }
        m_content->addChild(tabMenu);

        // Tab Body
        if (m_tab == 0) buildDecoTab(ac);
        else if (m_tab == 1) buildLimitTab(ac);
        else if (m_tab == 2) buildColorTab(ac);
        else buildSettingsTab(ac);

        // Footer Bar
        auto* footMenu = makeMenu();
        float fy = m_py + 16.5f;
        footMenu->addChild(makeBtn(tr(4), m_px + 52, fy, 80, 22,
                                   {68, 18, 28}, {255, 80, 105}, {255, 220, 225}, 0.34f,
                                   menu_selector(VoxPopup::onClear)));
        footMenu->addChild(makeBtn(gCfg.bgOverride ? tr(5) : tr(6), m_px + 138, fy, 78, 22,
                                   gCfg.bgOverride ? RGB{16, 62, 58} : RGB{30, 30, 42},
                                   gCfg.bgOverride ? RGB{70, 255, 215} : RGB{120, 125, 145},
                                   {240, 255, 250}, 0.33f,
                                   menu_selector(VoxPopup::onToggleBG)));
        footMenu->addChild(makeBtn(tr(7), m_px + m_pw - 68, fy, 114, 24,
                                   mixRGB(ac.prim, {180, 40, 215}, 0.45f), ac.core, {255, 255, 255}, 0.40f,
                                   menu_selector(VoxPopup::onDecorate)));
        m_content->addChild(footMenu);

        m_statusLbl = CCLabelBMFont::create("", "bigFont.fnt");
        m_statusLbl->setPosition(ccp(m_px + 266, fy));
        m_statusLbl->setScale(0.24f);
        m_statusLbl->setColor(toC3({205, 220, 245}));
        m_content->addChild(m_statusLbl);
        refreshStatus();

        syncPriorities();
    }

    // ---------- TAB 0: DECO (Classic Modes + 30 Themes + Live Preview) ----------
    void buildDecoTab(const ActiveColors& ac) {
        // Classic / Special Modes strip (restored: Polos, 3D, Coral, Reef, Anathema, B.Hole, Fish!)
        auto* mm = makeMenu();
        float modeY = m_py + m_ph - 69.0f;
        float mw = (m_pw - 24.0f - 4.0f * (MODE_COUNT - 1)) / MODE_COUNT;
        for (int i = 0; i < MODE_COUNT; ++i) {
            bool on = (gCfg.mode == i);
            float mx = m_px + 12.0f + mw * 0.5f + i * (mw + 4.0f);
            mm->addChild(makeBtn(MODE_NAMES[i], mx, modeY, mw, 18,
                                 on ? mixRGB(ac.sec, {20, 24, 44}, 0.50f) : RGB{18, 20, 36},
                                 on ? ac.core : RGB{90, 105, 145},
                                 on ? RGB{255, 255, 255} : RGB{180, 195, 220}, 0.25f,
                                 menu_selector(VoxPopup::onSelectMode), i));
        }
        m_content->addChild(mm);

        // 5x6 Grid of all 30 themes (left side) + accurate big live preview (right)
        float gridX = m_px + 12.0f;
        float gridTop = m_py + m_ph - 84.0f;
        float gridW = 314.0f;
        float gridH = 152.0f;
        int cols = 5, rows = 6;
        float cellW = (gridW - 3.0f * (cols - 1)) / cols;
        float cellH = (gridH - 3.0f * (rows - 1)) / rows;

        auto* tm = makeMenu();
        auto* pvDN = CCDrawNode::create();
        for (int i = 0; i < THEME_COUNT; ++i) {
            int r = i / cols, c = i % cols;
            float cx = gridX + c * (cellW + 3.0f);
            float cy = gridTop - (r + 1) * cellH - r * 3.0f;
            bool sel = (gCfg.themeIdx == i);

            auto* btnNode = CCNode::create();
            btnNode->setContentSize(CCSizeMake(cellW, cellH));
            auto* bdn = CCDrawNode::create();
            drawAccuratePreview(bdn, 1, 1, cellW - 2, cellH - 2, i, gCfg.mode, gCfg.paletteIdx, false);
            if (sel) {
                dnRect(bdn, 0, 0, cellW, cellH, ccc4f(0, 0, 0, 0), 1.6f, toC4F({255, 255, 255}, 1.0f));
            }
            btnNode->addChild(bdn);

            std::string nm = std::to_string(i + 1) + " " + THEMES[i].name;
            auto* tl = CCLabelBMFont::create(nm.c_str(), "bigFont.fnt");
            tl->setAnchorPoint(ccp(0.0f, 1.0f));
            tl->setPosition(ccp(3.0f, cellH - 2.0f));
            tl->setScale(0.18f);
            tl->setColor(toC3(sel ? RGB{255, 255, 255} : RGB{220, 230, 250}));
            btnNode->addChild(tl);

            auto* item = CCMenuItemSpriteExtra::create(btnNode, this, menu_selector(VoxPopup::onSelectTheme));
            item->setPosition(ccp(cx + cellW * 0.5f, cy + cellH * 0.5f));
            item->setTag(i);
            tm->addChild(item);
        }
        m_content->addChild(pvDN);
        m_content->addChild(tm);

        // Big Live Accurate Preview Panel (Right side)
        float px = gridX + gridW + 10.0f;
        float pw = m_px + m_pw - 12.0f - px;
        float py = m_py + 44.0f;
        float ph = gridTop - py;
        auto* bigDN = CCDrawNode::create();
        drawAccuratePreview(bigDN, px, py + 24.0f, pw, ph - 40.0f, gCfg.themeIdx, gCfg.mode, gCfg.paletteIdx, true);
        m_content->addChild(bigDN);

        addLbl(m_content, tr(20), px + pw * 0.5f, py + ph - 7.0f, 0.28f, ac.sec);
        std::string info = std::string(THEMES[gCfg.themeIdx].name) + " / " + MODE_NAMES[gCfg.mode];
        addLbl(m_content, info.c_str(), px + pw * 0.5f, py + 11.0f, 0.24f, {235, 240, 255});
    }

    // ---------- TAB 1: OBJECT LIMIT (Limits, Detail, Layer, Toggles, Hide Base) ----------
    void buildLimitTab(const ActiveColors& ac) {
        auto* m = makeMenu();
        float lx = m_px + 20.0f;
        float vx = m_px + 188.0f;
        float y0 = m_py + m_ph - 76.0f;

        // Row 1: Object Limit - [value] +
        addLbl(m_content, tr(8), lx, y0, 0.30f, {210, 225, 250}, ccp(0.0f, 0.5f));
        m->addChild(makeBtn("-", vx - 58, y0, 24, 19, {26, 20, 44}, ac.sec, {255, 255, 255}, 0.42f,
                            menu_selector(VoxPopup::onLimitStep), -250));
        m->addChild(makeBtn(std::to_string(gCfg.objLimit).c_str(), vx, y0, 82, 19, {14, 18, 34}, ac.prim, {255, 240, 160}, 0.34f,
                            menu_selector(VoxPopup::onLimitPreset)));
        m->addChild(makeBtn("+", vx + 58, y0, 24, 19, {26, 20, 44}, ac.sec, {255, 255, 255}, 0.42f,
                            menu_selector(VoxPopup::onLimitStep), 250));

        // Row 2: Detail Level
        const char* detNames[4] = { "LOW", "MED", "HIGH", "ULTRA" };
        addLbl(m_content, tr(9), lx, y0 - 26, 0.30f, {210, 225, 250}, ccp(0.0f, 0.5f));
        m->addChild(makeBtn(detNames[vclamp(gCfg.detail, 0, 3)], vx, y0 - 26, 140, 19, {20, 16, 40}, ac.prim, {255, 255, 255}, 0.34f,
                            menu_selector(VoxPopup::onCycleDetail)));

        // Row 3: BG Style
        const char* bgNames[5] = { "Auto Match", "Dark", "Void", "Neon", "Ocean" };
        addLbl(m_content, tr(10), lx, y0 - 52, 0.30f, {210, 225, 250}, ccp(0.0f, 0.5f));
        m->addChild(makeBtn(bgNames[vclamp(gCfg.bgStyle, 0, 4)], vx, y0 - 52, 140, 19, {20, 16, 40}, ac.prim, {255, 255, 255}, 0.32f,
                            menu_selector(VoxPopup::onCycleBGStyle)));

        // Row 4: Z-Layer
        const char* zNames[6] = { "B3", "B2", "B1", "T1", "T2", "T3" };
        addLbl(m_content, tr(11), lx, y0 - 78, 0.30f, {210, 225, 250}, ccp(0.0f, 0.5f));
        m->addChild(makeBtn(zNames[vclamp(gCfg.zLayerIdx, 0, 5)], vx, y0 - 78, 140, 19, {20, 16, 40}, ac.prim, {255, 255, 255}, 0.34f,
                            menu_selector(VoxPopup::onCycleLayer)));

        // Right-side Live Preview
        float pvX = m_px + 292.0f, pvY = m_py + 114.0f, pvW = 160.0f, pvH = 92.0f;
        auto* dn = CCDrawNode::create();
        drawAccuratePreview(dn, pvX, pvY, pvW, pvH, gCfg.themeIdx, gCfg.mode, gCfg.paletteIdx, true);
        m_content->addChild(dn);
        addLbl(m_content, tr(20), pvX + pvW * 0.5f, pvY + pvH + 8.0f, 0.25f, ac.sec);

        // Row 5: Deco feature toggles (12 buttons across 2 rows? clean 6+6!)
        struct Tog { const char* name; bool val; int id; };
        Tog togs1[6] = {
            { "BLK", gCfg.doBlk, 0 }, { "SLP", gCfg.doSlp, 1 }, { "SPK", gCfg.doSpk, 2 },
            { "SAW", gCfg.doSaw, 3 }, { "ORB", gCfg.doOrb, 4 }, { "PAD", gCfg.doPad, 5 }
        };
        Tog togs2[6] = {
            { "PRT", gCfg.doPrt, 6 }, { "3D", gCfg.do3D, 7 }, { "FX", gCfg.doFX, 8 },
            { "B.HOLE", gCfg.doBHole, 9 }, { "FISH", gCfg.doFish, 10 }, { "MULTI", gCfg.doMulti, 11 }
        };
        Tog hides[6] = {
            { "H.BLK", gCfg.hideBlk, 12 }, { "H.SLP", gCfg.hideSlp, 13 }, { "H.HAZ", gCfg.hideHaz, 14 },
            { "H.ORB", gCfg.hideOrb, 15 }, { "H.PAD", gCfg.hidePad, 16 }, { "H.PRT", gCfg.hidePrt, 17 }
        };

        float bw = (m_pw - 24.0f - 5.0f * 5.0f) / 6.0f;
        auto drawRow = [&](Tog arr[6], float ry, RGB onBd) {
            for (int i = 0; i < 6; ++i) {
                float bx = m_px + 12.0f + bw * 0.5f + i * (bw + 5.0f);
                m->addChild(makeBtn(arr[i].name, bx, ry, bw, 18,
                                    arr[i].val ? RGB{24, 34, 68} : RGB{18, 18, 28},
                                    arr[i].val ? onBd : RGB{70, 76, 98},
                                    arr[i].val ? RGB{255, 255, 255} : RGB{125, 132, 155},
                                    0.28f, menu_selector(VoxPopup::onToggleFlag), arr[i].id));
            }
        };
        drawRow(togs1, m_py + 90.0f, ac.sec);
        drawRow(togs2, m_py + 68.0f, ac.prim);
        drawRow(hides, m_py + 46.0f, {255, 130, 180});

        m_content->addChild(m);
    }

    // ---------- TAB 2: COLOR (17 Presets incl Rainbow + RGB Sliders) ----------
    void buildColorTab(const ActiveColors& ac) {
        addLbl(m_content, tr(25), m_px + 16.0f, m_py + m_ph - 66.0f, 0.27f, {195, 210, 235}, ccp(0.0f, 0.5f));

        auto* m = makeMenu();
        int cols = 4;
        float gx = m_px + 14.0f;
        float top = m_py + m_ph - 78.0f;
        float cw = (m_pw - 28.0f - 6.0f * (cols - 1)) / cols;
        float ch = 22.0f;

        for (int i = 0; i < PALETTE_COUNT && i < 16; ++i) {
            int r = i / cols, c = i % cols;
            float bx = gx + c * (cw + 6.0f);
            float by = top - (r + 1) * ch - r * 4.0f;
            bool sel = (gCfg.paletteIdx == i && !gCfg.useCustomRGB);

            auto* node = CCNode::create();
            node->setContentSize(CCSizeMake(cw, ch));
            auto* dn = CCDrawNode::create();
            RGB pBG = (i == 0) ? THEMES[gCfg.themeIdx].bg : PALETTES[i].bg;
            RGB pPR = (i == 0) ? THEMES[gCfg.themeIdx].prim : PALETTES[i].prim;
            RGB pSC = (i == 0) ? THEMES[gCfg.themeIdx].sec : PALETTES[i].sec;
            dnRect(dn, 0, 0, cw, ch, toC4F({16, 16, 28}, 0.95f), sel ? 1.8f : 1.0f, toC4F(sel ? RGB{255, 255, 255} : pPR, 0.95f));
            if (i == 1) { // Rainbow swatch!
                dnRect(dn, 3, 3, 8, ch - 6, toC4F(ac.mc[0], 1.0f));
                dnRect(dn, 11, 3, 8, ch - 6, toC4F(ac.mc[1], 1.0f));
                dnRect(dn, 19, 3, 8, ch - 6, toC4F(ac.mc[2], 1.0f));
                dnRect(dn, 27, 3, 8, ch - 6, toC4F(ac.mc[3], 1.0f));
            } else {
                dnRect(dn, 3, 3, 15, ch - 6, toC4F(pBG, 1.0f));
                dnRect(dn, 18, 3, 9, ch - 6, toC4F(pPR, 1.0f));
                dnRect(dn, 27, 3, 8, ch - 6, toC4F(pSC, 1.0f));
            }
            node->addChild(dn);

            auto* lbl = CCLabelBMFont::create(PALETTES[i].name, "bigFont.fnt");
            lbl->setAnchorPoint(ccp(0.0f, 0.5f));
            lbl->setPosition(ccp(40.0f, ch * 0.5f));
            lbl->setScale(0.28f);
            lbl->setColor(toC3({240, 245, 255}));
            node->addChild(lbl);

            auto* item = CCMenuItemSpriteExtra::create(node, this, menu_selector(VoxPopup::onSelectPalette));
            item->setPosition(ccp(bx + cw * 0.5f, by + ch * 0.5f));
            item->setTag(i);
            m->addChild(item);
        }

        // Custom RGB controls + swatch
        float ry = m_py + 62.0f;
        auto* swDN = CCDrawNode::create();
        dnRect(swDN, m_px + 16, ry - 16, 36, 32, toC4F(ac.prim, 1.0f), 1.2f, toC4F({255, 255, 255}, 0.9f));
        m_content->addChild(swDN);

        const char* chNames[3] = { "R", "G", "B" };
        int vals[3] = { gCfg.primRGB.r, gCfg.primRGB.g, gCfg.primRGB.b };
        for (int i = 0; i < 3; ++i) {
            float sx = m_px + 94.0f + i * 94.0f;
            std::string lbl = std::string(chNames[i]) + ":" + std::to_string(vals[i]);
            addLbl(m_content, lbl.c_str(), sx, ry + 13.0f, 0.28f, {230, 238, 255});
            m->addChild(makeBtn("-", sx - 20, ry - 7, 28, 18, {26, 20, 42}, ac.prim, {255, 255, 255}, 0.38f,
                                menu_selector(VoxPopup::onRGBStep), i * 2));
            m->addChild(makeBtn("+", sx + 20, ry - 7, 28, 18, {26, 20, 42}, ac.prim, {255, 255, 255}, 0.38f,
                                menu_selector(VoxPopup::onRGBStep), i * 2 + 1));
        }

        m->addChild(makeBtn(tr(12), m_px + m_pw - 64, ry + 6, 102, 18, {68, 24, 34}, {255, 95, 130}, {255, 235, 240}, 0.28f,
                            menu_selector(VoxPopup::onThemeDefColor)));
        m->addChild(makeBtn(gCfg.doMulti ? "MULTI: ON" : "MULTI: OFF", m_px + m_pw - 64, ry - 15, 102, 18,
                            gCfg.doMulti ? RGB{48, 22, 74} : RGB{22, 22, 34},
                            gCfg.doMulti ? RGB{255, 90, 235} : RGB{90, 100, 120},
                            {255, 255, 255}, 0.28f,
                            menu_selector(VoxPopup::onToggleFlag), 11));
        m_content->addChild(m);
    }

    // ---------- TAB 3: SETTINGS (Glow, Seamless, Spin Saws, Rays, Reset) ----------
    void buildSettingsTab(const ActiveColors& ac) {
        auto* m = makeMenu();
        float lx = m_px + 24.0f;
        float vx = m_px + 190.0f;
        float y  = m_py + m_ph - 82.0f;

        auto rowBool = [&](const char* lbl, bool on, int id, float ry) {
            addLbl(m_content, lbl, lx, ry, 0.30f, {215, 225, 250}, ccp(0.0f, 0.5f));
            m->addChild(makeBtn(on ? "ON" : "OFF", vx, ry, 92, 19,
                                on ? RGB{20, 62, 58} : RGB{44, 20, 30},
                                on ? RGB{70, 255, 215} : RGB{255, 85, 120},
                                {255, 255, 255}, 0.32f,
                                menu_selector(VoxPopup::onToggleSetting), id));
        };

        rowBool(tr(14), gCfg.seamless,   0, y);
        rowBool(tr(16), gCfg.rotSaws,    1, y - 28);
        rowBool(tr(17), gCfg.airBeams,   2, y - 56);
        rowBool("BG Override", gCfg.bgOverride, 3, y - 84);

        // Glow intensity 1x / 2x / 3x
        addLbl(m_content, tr(15), lx, y - 112, 0.30f, {215, 225, 250}, ccp(0.0f, 0.5f));
        std::string gTxt = std::to_string(gCfg.glowLevel) + "X GLOW";
        m->addChild(makeBtn(gTxt.c_str(), vx, y - 112, 92, 19,
                            mixRGB(ac.prim, {22, 16, 40}, 0.45f), ac.core, {255, 255, 255}, 0.30f,
                            menu_selector(VoxPopup::onCycleGlow)));

        // Right column: preview + action buttons
        float rx = m_px + 362.0f;
        auto* dn = CCDrawNode::create();
        drawAccuratePreview(dn, m_px + 282, m_py + 124, 166, 86, gCfg.themeIdx, gCfg.mode, gCfg.paletteIdx, true);
        m_content->addChild(dn);
        m->addChild(makeBtn(tr(18), rx, m_py + 94, 140, 22, {26, 26, 48}, ac.sec, {225, 245, 255}, 0.28f,
                            menu_selector(VoxPopup::onResetBtnPos)));
        m->addChild(makeBtn(tr(19), rx, m_py + 64, 140, 22, {68, 18, 30}, {255, 75, 110}, {255, 225, 230}, 0.28f,
                            menu_selector(VoxPopup::onResetAll)));

        m_content->addChild(m);
    }

    // ---------- Callbacks ----------
    void onClose(CCObject*) {
        saveCfg();
        this->removeFromParentAndCleanup(true);
    }
    void onSelectTab(CCObject* s) {
        m_tab = static_cast<CCNode*>(s)->getTag();
        rebuild();
    }
    void onLangCycle(CCObject*) {
        gCfg.lang = (gCfg.lang + 1) % 4;
        saveCfg(); rebuild();
    }
    void onSelectMode(CCObject* s) {
        gCfg.mode = vclamp(static_cast<CCNode*>(s)->getTag(), 0, MODE_COUNT - 1);
        if (gCfg.mode == static_cast<int>(DecoMode::BlackHole)) gCfg.doBHole = true;
        if (gCfg.mode == static_cast<int>(DecoMode::Fish)) gCfg.doFish = true;
        if (gCfg.mode == static_cast<int>(DecoMode::Mode3D)) gCfg.do3D = true;
        saveCfg(); rebuild();
    }
    void onSelectTheme(CCObject* s) {
        gCfg.themeIdx = vclamp(static_cast<CCNode*>(s)->getTag(), 0, THEME_COUNT - 1);
        gCfg.useCustomRGB = false;
        saveCfg(); rebuild();
    }
    void onLimitStep(CCObject* s) {
        gCfg.objLimit = vclamp(gCfg.objLimit + static_cast<CCNode*>(s)->getTag(), 250, 10000);
        saveCfg(); rebuild();
    }
    void onLimitPreset(CCObject*) {
        static const int P[5] = { 1000, 2000, 3500, 6000, 10000 };
        int next = P[0];
        for (int i = 0; i < 5; ++i) {
            if (gCfg.objLimit < P[i]) { next = P[i]; break; }
        }
        gCfg.objLimit = next;
        saveCfg(); rebuild();
    }
    void onCycleDetail(CCObject*)  { gCfg.detail = (gCfg.detail + 1) % 4; saveCfg(); rebuild(); }
    void onCycleBGStyle(CCObject*) { gCfg.bgStyle = (gCfg.bgStyle + 1) % 5; saveCfg(); rebuild(); }
    void onCycleLayer(CCObject*)   { gCfg.zLayerIdx = (gCfg.zLayerIdx + 1) % 6; saveCfg(); rebuild(); }
    void onCycleGlow(CCObject*)    { gCfg.glowLevel = (gCfg.glowLevel % 3) + 1; saveCfg(); rebuild(); }

    void onToggleFlag(CCObject* s) {
        switch (static_cast<CCNode*>(s)->getTag()) {
            case 0: gCfg.doBlk = !gCfg.doBlk; break;
            case 1: gCfg.doSlp = !gCfg.doSlp; break;
            case 2: gCfg.doSpk = !gCfg.doSpk; break;
            case 3: gCfg.doSaw = !gCfg.doSaw; break;
            case 4: gCfg.doOrb = !gCfg.doOrb; break;
            case 5: gCfg.doPad = !gCfg.doPad; break;
            case 6: gCfg.doPrt = !gCfg.doPrt; break;
            case 7: gCfg.do3D = !gCfg.do3D; break;
            case 8: gCfg.doFX = !gCfg.doFX; break;
            case 9: gCfg.doBHole = !gCfg.doBHole; break;
            case 10: gCfg.doFish = !gCfg.doFish; break;
            case 11: gCfg.doMulti = !gCfg.doMulti; break;
            case 12: gCfg.hideBlk = !gCfg.hideBlk; break;
            case 13: gCfg.hideSlp = !gCfg.hideSlp; break;
            case 14: gCfg.hideHaz = !gCfg.hideHaz; break;
            case 15: gCfg.hideOrb = !gCfg.hideOrb; break;
            case 16: gCfg.hidePad = !gCfg.hidePad; break;
            case 17: gCfg.hidePrt = !gCfg.hidePrt; break;
        }
        saveCfg(); rebuild();
    }

    void onToggleSetting(CCObject* s) {
        switch (static_cast<CCNode*>(s)->getTag()) {
            case 0: gCfg.seamless = !gCfg.seamless; break;
            case 1: gCfg.rotSaws = !gCfg.rotSaws; break;
            case 2: gCfg.airBeams = !gCfg.airBeams; break;
            case 3: gCfg.bgOverride = !gCfg.bgOverride; break;
        }
        saveCfg(); rebuild();
    }

    void onSelectPalette(CCObject* s) {
        int id = vclamp(static_cast<CCNode*>(s)->getTag(), 0, PALETTE_COUNT - 1);
        gCfg.paletteIdx = id;
        gCfg.useCustomRGB = false;
        if (id == 1) gCfg.doMulti = true;
        saveCfg(); rebuild();
    }

    void onRGBStep(CCObject* s) {
        int tag = static_cast<CCNode*>(s)->getTag();
        int ch = tag / 2;
        int d = (tag % 2 == 1) ? 15 : -15;
        if (!gCfg.useCustomRGB) {
            ActiveColors cur = resolveColors(gCfg.themeIdx, gCfg.mode, gCfg.paletteIdx);
            gCfg.primRGB = cur.prim;
            gCfg.secRGB  = cur.sec;
            gCfg.useCustomRGB = true;
        }
        if (ch == 0) gCfg.primRGB.r = vclamp(gCfg.primRGB.r + d, 0, 255);
        if (ch == 1) gCfg.primRGB.g = vclamp(gCfg.primRGB.g + d, 0, 255);
        if (ch == 2) gCfg.primRGB.b = vclamp(gCfg.primRGB.b + d, 0, 255);
        saveCfg(); rebuild();
    }

    void onThemeDefColor(CCObject*) {
        gCfg.paletteIdx = 0;
        gCfg.useCustomRGB = false;
        gCfg.doMulti = false;
        saveCfg(); rebuild();
    }

    void onToggleBG(CCObject*) {
        gCfg.bgOverride = !gCfg.bgOverride;
        saveCfg(); rebuild();
    }

    void onClear(CCObject*) {
        clearGeneratedDeco();
        if (m_statusLbl) m_statusLbl->setString(tr(24));
    }

    void onDecorate(CCObject*) {
        saveCfg();
        int n = runAutoDeco();
        if (m_statusLbl) {
            if (n <= 0) m_statusLbl->setString(tr(23));
            else m_statusLbl->setString((std::string(tr(22)) + " " + std::to_string(n)).c_str());
        }
    }

    void onResetBtnPos(CCObject*) {
        auto win = CCDirector::sharedDirector()->getWinSize();
        Mod::get()->setSavedValue<float>("v10-btnx", win.width - 102.0f);
        Mod::get()->setSavedValue<float>("v10-btny", win.height - 68.0f);
        if (auto* ui = EditorUI::get()) {
            if (auto* btn = ui->getChildByID("vox-float-btn")) {
                btn->setPosition(ccp(win.width - 102.0f, win.height - 68.0f));
            }
        }
    }

    void onResetAll(CCObject*) {
        gCfg = Config{};
        saveCfg(); rebuild();
    }

public:
    bool init() override {
        if (!CCLayerColor::initWithColor(ccc4(4, 5, 14, 195))) return false;
        loadCfg();
        auto win = CCDirector::sharedDirector()->getWinSize();
        m_pw = std::min(488.0f, win.width - 28.0f);
        m_ph = std::min(286.0f, win.height - 20.0f);
        m_px = (win.width - m_pw) * 0.5f;
        m_py = (win.height - m_ph) * 0.5f;

        this->setTouchEnabled(true);
        this->setKeypadEnabled(true);
        rebuild();
        return true;
    }

    void onEnter() override {
        CCLayerColor::onEnter();
        syncPriorities();
    }

    void onExit() override {
        CCDirector::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
        CCLayerColor::onExit();
    }

    void registerWithTouchDispatcher() override {
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -450, true);
    }

    bool ccTouchBegan(CCTouch*, CCEvent*) override { return true; }
    void keyBackClicked() override { onClose(nullptr); }

    static VoxPopup* create() {
        auto* p = new VoxPopup();
        if (p && p->init()) {
            p->autorelease();
            return p;
        }
        CC_SAFE_DELETE(p);
        return nullptr;
    }

    static void show() {
        auto* scene = CCDirector::sharedDirector()->getRunningScene();
        if (!scene) return;
        if (auto* old = scene->getChildByID("vox-popup-layer")) {
            old->removeFromParentAndCleanup(true);
        }
        auto* pop = VoxPopup::create();
        pop->setID("vox-popup-layer");
        scene->addChild(pop, 999);
    }
};

// =========================================================================
// Movable Graffiti "V" Editor Button
// =========================================================================

class VoxFloatBtn : public CCLayer {
private:
    bool m_dragging = false;
    bool m_moved    = false;
    CCPoint m_touchStart;
    CCPoint m_btnStart;
    float m_sz = 34.0f;

public:
    bool init() override {
        if (!CCLayer::init()) return false;
        this->setContentSize(CCSizeMake(m_sz, m_sz));
        this->setAnchorPoint(ccp(0.5f, 0.5f));
        this->ignoreAnchorPointForPosition(false);

        auto* dn = CCDrawNode::create();
        // Futuristic dark violet frame + neon pink-to-cyan graffiti V emblem
        dnRect(dn, -1.5f, -1.5f, m_sz + 3.0f, m_sz + 3.0f, toC4F({255, 65, 200}, 0.25f), 0.0f);
        dnRect(dn, 0.0f, 0.0f, m_sz, m_sz, toC4F({14, 10, 26}, 0.94f), 1.6f, toC4F({185, 85, 255}, 1.0f));
        // Stylized V mark
        dn->drawSegment(ccp(8.0f, m_sz - 8.0f), ccp(m_sz * 0.5f, 7.0f), 2.8f, toC4F({255, 85, 200}, 1.0f));
        dn->drawSegment(ccp(m_sz - 8.0f, m_sz - 8.0f), ccp(m_sz * 0.5f, 7.0f), 2.8f, toC4F({70, 235, 255}, 1.0f));
        dn->drawSegment(ccp(10.0f, m_sz - 9.0f), ccp(m_sz * 0.5f, 8.5f), 1.0f, toC4F({255, 255, 255}, 0.95f));
        dn->drawSegment(ccp(m_sz - 10.0f, m_sz - 9.0f), ccp(m_sz * 0.5f, 8.5f), 1.0f, toC4F({255, 255, 255}, 0.95f));
        this->addChild(dn);

        this->setTouchEnabled(true);
        return true;
    }

    void registerWithTouchDispatcher() override {
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -300, true);
    }

    void onExit() override {
        CCDirector::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
        CCLayer::onExit();
    }

    bool ccTouchBegan(CCTouch* t, CCEvent*) override {
        CCPoint p = t->getLocation();
        CCPoint lp = this->convertToNodeSpace(p);
        if (lp.x >= -4 && lp.x <= m_sz + 4 && lp.y >= -4 && lp.y <= m_sz + 4) {
            m_dragging = true;
            m_moved = false;
            m_touchStart = p;
            m_btnStart = this->getPosition();
            this->setScale(0.92f);
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* t, CCEvent*) override {
        if (!m_dragging) return;
        CCPoint d = ccpSub(t->getLocation(), m_touchStart);
        if (ccpLength(d) > 8.0f) m_moved = true;
        if (m_moved) {
            auto win = CCDirector::sharedDirector()->getWinSize();
            float nx = vclamp(m_btnStart.x + d.x, 20.0f, win.width - 20.0f);
            float ny = vclamp(m_btnStart.y + d.y, 20.0f, win.height - 20.0f);
            this->setPosition(ccp(nx, ny));
        }
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        if (!m_dragging) return;
        m_dragging = false;
        this->setScale(1.0f);
        if (m_moved) {
            Mod::get()->setSavedValue<float>("v10-btnx", this->getPositionX());
            Mod::get()->setSavedValue<float>("v10-btny", this->getPositionY());
        } else {
            VoxPopup::show();
        }
    }

    void ccTouchCancelled(CCTouch* t, CCEvent* e) override { ccTouchEnded(t, e); }

    static VoxFloatBtn* create() {
        auto* b = new VoxFloatBtn();
        if (b && b->init()) {
            b->autorelease();
            return b;
        }
        CC_SAFE_DELETE(b);
        return nullptr;
    }
};

} // namespace vox

// =========================================================================
// EditorUI Hook
// =========================================================================

class $modify(VoxEditorUI, EditorUI) {
    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;
        vox::loadCfg();

        auto win = CCDirector::sharedDirector()->getWinSize();
        float bx = Mod::get()->getSavedValue<float>("v10-btnx", win.width - 102.0f);
        float by = Mod::get()->getSavedValue<float>("v10-btny", win.height - 68.0f);
        bx = vox::vclamp(bx, 20.0f, win.width - 20.0f);
        by = vox::vclamp(by, 20.0f, win.height - 20.0f);

        auto* btn = vox::VoxFloatBtn::create();
        btn->setID("vox-float-btn");
        btn->setPosition(ccp(bx, by));
        this->addChild(btn, 120);
        return true;
    }
};
