#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/utils/cocos.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <unordered_map>
#include <vector>

using namespace geode::prelude;

static constexpr float kPi = 3.14159265f;
static constexpr float kDegToRad = 0.0174532925f;
static constexpr float kRadToDeg = 57.2957795f;
static constexpr int kDecoGroupTag = 99;
static constexpr int kThemeCount = 30;

enum class Lang : int { ID = 0, EN = 1, ES = 2, RU = 3 };
enum class StudioTab : int { Themes = 0, Color = 1, Config = 2 };
enum class DetailLevel : int { Minimal = 0, Medium = 1, Full = 2, Ultra = 3 };
enum class BgStyle : int {
    Matched = 0, AccentFrame = 1, CyberGrid = 2, VoidVortex = 3,
    Starfield = 4, AquaticRays = 5, MinimalDark = 6
};

struct LocStrings {
    const char* tabThemes;
    const char* tabColor;
    const char* tabConfig;
    const char* clear;
    const char* decorate;
    const char* bgOn;
    const char* bgOff;
    const char* objLimit;
    const char* unlimited;
    const char* detail;
    const char* bgStyle;
    const char* layer;
    const char* langLabel;
    const char* reset;
    const char* needSel;
    const char* noMatch;
    const char* limitHit;
    const char* cleared;
    const char* colorHint;
};

static const std::array<LocStrings, 4> kLoc = {{
    {"TEMA 30", "WARNA", "SETING", "HAPUS", "DEKORASI!", "BG: ON", "BG: OFF",
     "Limit Objek", "Tanpa Batas", "Detail", "Gaya BG", "Layer", "Bahasa",
     "Tema Asli", "Seleksi blok/spike/saw/orb/pad/portal dulu!", "Tidak ada objek sesuai toggle.",
     "Batas objek tercapai", "Deco dihapus", "Override warna tema (opsional):"},
    {"THEMES 30", "COLOR", "CONFIG", "CLEAR", "DECORATE!", "BG: ON", "BG: OFF",
     "Object Limit", "Unlimited", "Detail", "BG Style", "Layer", "Language",
     "Theme Def", "Select blocks, spikes, saws, orbs, pads, or portals first!", "No objects match toggles.",
     "Object limit reached", "Cleared deco", "Override theme palette (optional):"},
    {"TEMAS 30", "COLOR", "AJUSTES", "BORRAR", "DECORAR!", "FONDO: SI", "FONDO: NO",
     "Límite Obj.", "Sin límite", "Detalle", "Estilo Fondo", "Capa", "Idioma",
     "Por Def.", "¡Selecciona bloques, púas, sierras, orbes, pads o portales!", "Ningún objeto coincide.",
     "Límite alcanzado", "Deco eliminada", "Sobrescribir paleta (opcional):"},
    {"ТЕМЫ 30", "ЦВЕТ", "ОПЦИИ", "СБРОС", "СОЗДАТЬ!", "ФОН: ВКЛ", "ФОН: ВЫКЛ",
     "Лимит объ.", "Без лимита", "Детали", "Стиль фона", "Слой", "Язык",
     "Сбросить", "Выдели блоки, шипы, пилы, орбы, батуты или порталы!", "Нет подходящих объектов.",
     "Достигнут лимит", "Декор удалён", "Переопределить цвет (по желанию):"}
}};

static const std::array<const char*, 4> kLangCodes = {{"ID", "EN", "ES", "RU"}};
static const std::array<const char*, 4> kDetailNames = {{"Min", "Med", "Full", "Ultra"}};
static const std::array<const char*, 7> kBgNames = {{
    "Auto Match", "Frame", "CyberGrid", "VoidVortex", "Starfield", "AquaRays", "Minimal"
}};

struct ColorPalette {
    const char* name;
    bool isDark;
    bool isAquatic;
    bool hasBlackHole;
    bool isHell;
    ccColor3B bgTop;
    ccColor3B bg;
    ccColor3B ground1;
    ccColor3B ground2;
    ccColor3B line;
    ccColor3B block;
    ccColor3B inner;
    ccColor3B trim;
    ccColor3B accent;
    ccColor3B shadow;
    ccColor3B alt1;
    ccColor3B alt2;
};

// 30 signature palettes matching preview_30.png 1:1
static const std::array<ColorPalette, kThemeCount> kThemes = {{
    {"1 Amethyst",   true,  false, false, false, {48,22,82},   {18,8,34},    {14,6,26},   {8,3,16},    {188,128,255},{38,16,68},   {24,10,46},  {186,122,255},{244,218,255},{10,4,20},   {156,88,242}, {252,238,255}},
    {"2 Cosmic",     true,  false, true,  false, {16,28,72},   {6,10,30},    {6,10,24},   {3,5,14},    {108,168,255},{14,26,64},   {8,16,42},   {116,178,255},{220,240,255},{4,6,18},    {72,138,255}, {244,250,255}},
    {"3 Lava",       true,  false, false, true,  {62,20,6},    {22,8,4},     {16,6,3},    {8,3,2},     {255,118,38}, {46,16,8},    {28,8,4},    {255,108,28}, {255,212,72}, {10,3,2},    {242,68,22},  {255,232,148}},
    {"4 Ice",        false, false, false, false, {34,112,172}, {14,54,96},   {12,42,76},  {6,24,46},   {158,236,255},{26,96,154},  {16,68,118}, {148,234,255},{236,252,255},{8,32,58},   {88,198,248}, {250,255,255}},
    {"5 Jungle",     true,  false, false, false, {24,62,18},   {10,28,8},    {8,22,6},    {4,12,3},    {118,226,64}, {22,58,18},   {12,36,10},  {104,218,52}, {204,255,126},{6,18,5},    {64,176,38},  {224,255,168}},
    {"6 Temple",     true,  false, false, false, {66,46,12},   {26,18,6},    {20,14,4},   {10,7,2},    {244,196,52}, {62,42,10},   {38,26,6},   {242,192,42}, {255,238,142},{14,9,2},    {218,152,24}, {255,248,196}},
    {"7 Circuit",    true,  false, false, false, {10,48,28},   {4,20,12},    {4,16,10},   {2,8,5},     {76,242,138}, {10,42,24},   {6,26,14},   {72,238,132}, {198,255,214},{3,12,7},    {38,198,108}, {228,255,236}},
    {"8 Castle",     true,  false, false, false, {46,58,76},   {22,30,42},   {18,24,34},  {10,14,20},  {178,198,222},{44,58,78},   {28,38,54},  {168,190,214},{232,242,252},{12,16,24},  {108,132,162},{244,248,255}},
    {"9 Candy",      false, false, false, false, {158,64,116}, {92,32,72},   {68,24,52},  {42,14,34},  {255,186,222},{166,76,124}, {122,48,92}, {255,168,214},{255,240,248},{62,22,46},  {246,122,184},{255,248,252}},
    {"10 Ocean",     true,  true,  false, false, {14,72,126},  {6,30,62},    {5,22,48},   {3,12,28},   {72,208,255}, {12,56,102},  {8,36,72},   {64,198,248}, {192,246,255},{4,18,38},   {48,162,234}, {226,250,255}},
    {"11 Industrl",  true,  false, false, false, {44,38,24},   {18,16,10},   {14,12,8},   {8,7,4},     {238,188,36}, {36,30,22},   {20,18,14},  {234,182,32}, {255,232,118},{8,7,5},     {206,148,24}, {255,242,164}},
    {"12 Sakura",    false, false, false, false, {118,58,84},  {62,28,48},   {46,20,36},  {28,12,22},  {248,176,204},{112,54,82},  {78,36,58},  {246,162,196},{255,236,244},{42,18,32},  {236,128,168},{255,248,252}},
    {"13 Desert",    true,  false, false, false, {88,52,22},   {38,22,10},   {28,16,8},   {16,9,4},    {228,168,78}, {84,48,20},   {58,32,14},  {224,158,68}, {252,224,148},{24,12,6},   {196,126,48}, {255,240,192}},
    {"14 Toxic",     true,  false, false, false, {24,52,14},   {10,24,6},    {8,18,4},    {4,10,2},    {148,255,58}, {22,52,14},   {12,32,8},   {136,246,48}, {222,255,148},{6,14,4},    {92,216,32},  {240,255,196}},
    {"15 Steam",     true,  false, false, false, {66,38,16},   {28,16,8},    {20,12,6},   {12,7,3},    {218,148,68}, {58,34,16},   {36,20,10},  {212,138,58}, {248,206,128},{16,9,4},    {182,108,38}, {252,226,164}},
    {"16 Void",      true,  false, true,  false, {24,18,64},   {8,6,26},     {6,4,18},    {3,2,10},    {96,118,255}, {18,16,56},   {10,8,34},   {92,126,255}, {186,196,255},{4,3,14},    {152,82,255}, {228,234,255}},
    {"17 Neon",      true,  false, false, false, {44,12,68},   {16,4,28},    {12,3,22},   {6,2,12},    {255,68,206}, {22,12,48},   {12,6,28},   {52,238,255}, {255,96,214}, {6,3,16},    {255,68,206}, {224,252,255}},
    {"18 Snow",      false, false, false, false, {62,136,192}, {32,76,122},  {24,58,96},  {14,34,62},  {224,244,255},{48,118,168}, {32,84,128}, {214,240,255},{252,254,255},{16,44,72},  {142,208,242},{255,255,255}},
    {"19 Blood",     true,  false, false, true,  {58,10,16},   {22,4,6},     {16,3,5},    {8,2,3},     {232,48,58},  {48,10,14},   {28,6,8},    {228,44,54},  {255,148,142},{12,2,4},    {184,24,36},  {255,212,208}},
    {"20 Forest",    true,  false, false, false, {36,52,18},   {14,24,8},    {12,18,6},   {6,10,4},    {132,208,68}, {46,32,16},   {30,20,10},  {118,198,58}, {198,248,128},{12,8,4},    {82,168,42},  {218,255,164}},
    {"21 Gothic",    true,  false, false, true,  {42,26,38},   {16,10,18},   {12,8,14},   {6,4,8},     {218,208,224},{30,20,30},   {18,12,18},  {216,208,222},{232,68,96},  {8,5,8},     {192,42,68},  {246,242,248}},
    {"22 Matrix",    true,  false, false, false, {8,34,14},    {3,14,6},     {2,10,4},    {1,5,2},     {58,238,88},  {8,28,12},    {4,16,6},    {52,226,78},  {178,255,186},{2,8,3},     {28,186,58},  {218,255,222}},
    {"23 Sunset",    true,  false, false, false, {96,32,68},   {38,14,42},   {28,10,32},  {16,6,18},   {248,196,68}, {86,28,58},   {58,18,40},  {242,164,56}, {255,224,116},{24,8,20},   {238,88,68},  {255,242,172}},
    {"24 Crypt",     true,  false, false, false, {38,48,32},   {16,22,14},   {12,16,10},  {6,9,5},     {148,198,118},{34,44,30},   {22,28,18},  {136,186,104},{214,242,188},{10,14,8},   {98,148,78},  {234,248,218}},
    {"25 Cloudy",    false, false, false, false, {64,166,226}, {28,104,168}, {22,78,132}, {12,48,88},  {232,244,255},{42,138,198}, {28,106,162},{226,242,255},{255,255,255},{16,64,104}, {158,216,248},{255,255,255}},
    {"26 Honey",     true,  false, false, false, {78,52,20},   {34,22,8},    {26,16,6},   {14,9,3},    {248,192,68}, {68,44,16},   {44,28,10},  {242,182,58}, {255,232,148},{18,12,4},   {216,146,32}, {255,244,192}},
    {"27 Retro",     true,  false, false, false, {34,20,76},   {14,8,36},    {10,6,26},   {5,3,14},    {255,196,48}, {26,18,62},   {16,10,42},  {248,182,42}, {255,96,216}, {8,5,22},    {255,86,212}, {255,244,168}},
    {"28 Marble",    false, false, false, false, {146,148,158},{92,96,108},  {68,72,82},  {44,48,56},  {236,224,186},{174,176,182},{142,144,152},{232,216,172},{255,250,236},{82,84,92},  {214,198,152},{255,255,248}},
    {"29 Thunder",   true,  false, false, false, {32,34,62},   {12,14,28},   {9,10,20},   {5,6,12},    {255,226,56}, {24,26,48},   {14,16,32},  {252,222,48}, {255,248,162},{8,8,18},    {238,196,28}, {255,252,208}},
    {"30 Royal",     true,  false, false, false, {58,28,88},   {24,10,42},   {18,8,32},   {10,4,18},   {248,204,58}, {46,20,74},   {28,12,48},  {246,198,48}, {255,238,152},{12,6,22},   {212,158,28}, {255,248,202}}
}};

struct ColorOverride {
    const char* name;
    ccColor3B trim;
    ccColor3B block;
    ccColor3B bg;
    ccColor3B accent;
};

static const std::array<ColorOverride, 16> kColorOverrides = {{
    {"Void",     {142,98,255}, {18,14,44},  {8,6,22},    {228,198,255}},
    {"R.Pink",   {242,74,142}, {38,12,24},  {14,4,10},   {255,184,214}},
    {"Violet",   {188,82,255}, {30,12,48},  {12,4,22},   {238,196,255}},
    {"Crimson",  {238,42,62},  {42,8,14},   {16,3,6},    {255,148,162}},
    {"Cyber",    {58,218,255}, {12,32,58},  {5,14,28},   {196,248,255}},
    {"Emerald",  {58,236,136}, {10,38,24},  {4,16,10},   {192,255,220}},
    {"Gold",     {248,196,46}, {48,34,10},  {20,14,4},   {255,242,162}},
    {"Inferno",  {255,96,28},  {46,14,6},   {18,5,2},    {255,212,118}},
    {"Toxic",    {148,255,48}, {22,44,10},  {8,18,4},    {226,255,158}},
    {"Ice",      {146,232,255},{24,78,126}, {10,34,64},  {238,252,255}},
    {"Sakura",   {248,158,198},{84,38,62},  {42,18,32},  {255,232,242}},
    {"Aqua",     {52,226,216}, {12,46,56},  {5,20,28},   {196,255,248}},
    {"Silver",   {212,222,238},{44,50,64},  {18,22,30},  {248,250,255}},
    {"Sunset",   {255,146,58}, {64,22,48},  {26,8,24},   {255,228,136}},
    {"Neon",     {255,68,214}, {26,10,54},  {10,4,24},   {72,246,255}},
    {"Obsidian", {188,188,204},{14,14,20},  {5,5,8},     {242,242,250}}
}};

struct StudioConfig {
    Lang lang = Lang::ID;
    StudioTab tab = StudioTab::Themes;
    int themeIdx = 15; // 16 Void default
    bool useColorOverride = false;
    bool useCustomRGB = false;
    int colorOverrideIdx = 0;
    ccColor3B customRGB = {168, 86, 255};
    DetailLevel detail = DetailLevel::Ultra;
    BgStyle bgStyle = BgStyle::Matched;
    int layer = 6;
    int objectLimit = 12000; // 0 = unlimited
    bool bgEnabled = true;
    bool doBlocks = true;
    bool doSlopes = true;
    bool doSpikes = true;
    bool doSaws = true;
    bool doOrbs = true;
    bool doPads = true;
    bool doPortals = true;
    bool extrude3D = true;
    bool spawnFX = true;
    bool hideBlocks = true;
    bool hideSlopes = true;
    bool hideHazards = true;
    bool hideOrbs = false;
    bool hidePads = false;
    bool hidePortals = false;
};

static StudioConfig g_cfg;

static ccColor3B blendColor(ccColor3B a, ccColor3B b, float t) {
    t = std::clamp(t, 0.f, 1.f);
    return {
        static_cast<GLubyte>(std::clamp(a.r + (b.r - a.r) * t, 0.f, 255.f)),
        static_cast<GLubyte>(std::clamp(a.g + (b.g - a.g) * t, 0.f, 255.f)),
        static_cast<GLubyte>(std::clamp(a.b + (b.b - a.b) * t, 0.f, 255.f))
    };
}

static ColorPalette getThemePalette(int idx) {
    return kThemes[std::clamp(idx, 0, kThemeCount - 1)];
}

static ColorPalette getActivePalette() {
    ColorPalette p = getThemePalette(g_cfg.themeIdx);
    if (g_cfg.useCustomRGB) {
        ccColor3B c = g_cfg.customRGB;
        p.bgTop = blendColor({0,0,0}, c, 0.25f);
        p.bg = blendColor({0,0,0}, c, 0.11f);
        p.ground1 = blendColor({0,0,0}, c, 0.14f);
        p.ground2 = blendColor({0,0,0}, c, 0.06f);
        p.line = blendColor(c, {255,255,255}, 0.28f);
        p.block = blendColor({0,0,0}, c, 0.26f);
        p.inner = blendColor({0,0,0}, c, 0.15f);
        p.trim = blendColor(c, {255,255,255}, 0.16f);
        p.accent = blendColor(c, {255,255,255}, 0.56f);
        p.shadow = blendColor({0,0,0}, c, 0.07f);
        p.alt1 = blendColor(c, {255,255,255}, 0.36f);
        p.alt2 = blendColor(c, {255,255,255}, 0.72f);
    } else if (g_cfg.useColorOverride) {
        const auto& ov = kColorOverrides[std::clamp(g_cfg.colorOverrideIdx, 0, 15)];
        p.trim = ov.trim;
        p.line = blendColor(ov.trim, {255,255,255}, 0.18f);
        p.block = ov.block;
        p.inner = blendColor(ov.block, {0,0,0}, 0.38f);
        p.bg = ov.bg;
        p.bgTop = blendColor(ov.bg, ov.trim, 0.28f);
        p.ground1 = blendColor(ov.bg, {0,0,0}, 0.25f);
        p.ground2 = blendColor(ov.bg, {0,0,0}, 0.52f);
        p.accent = ov.accent;
        p.alt1 = ov.trim;
        p.alt2 = blendColor(ov.accent, {255,255,255}, 0.32f);
        p.shadow = blendColor({0,0,0}, ov.block, 0.25f);
    }
    return p;
}

static ccColor3B getChannelPreviewColor(const ColorPalette& pal, int ch, GLubyte& opOut) {
    opOut = 255;
    switch (ch) {
        case 1: return pal.block;
        case 2: return pal.inner;
        case 3: return pal.trim;
        case 4: return pal.accent;
        case 5: return pal.shadow;
        case 6: opOut = 48; return blendColor(pal.trim, pal.accent, 0.25f);
        case 7: opOut = 88; return pal.accent;
        case 8: return pal.alt1;
        case 9: return pal.alt2;
        case 10: opOut = 38; return pal.trim;
        case 11: return {6, 5, 12};
        case 12: return blendColor(pal.bg, pal.bgTop, 0.25f);
        case 13: return blendColor(pal.bg, pal.bgTop, 0.50f);
        case 14: return blendColor(pal.bg, pal.bgTop, 0.75f);
        case 15: return pal.bgTop;
        case 17: return blendColor(pal.accent, {255,255,255}, 0.45f);
        case 20: return {255,218,48};
        case 21: return {255,86,198};
        case 22: return {255,62,68};
        case 23: return {64,212,255};
        case 24: return {68,248,122};
        case 25: return {192,88,255};
        case 26: return {255,158,48};
        case 27: return {16,14,24};
        case 28: return {224,236,255};
        default: return pal.trim;
    }
}

static bool isAsciiStr(const char* s) {
    if (!s) return true;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(s); *p; ++p)
        if (*p >= 0x80) return false;
    return true;
}

static CCNode* makeText(const char* s, float scale, ccColor3B col, bool bold = false) {
    if (isAsciiStr(s)) {
        auto lbl = CCLabelBMFont::create(s, bold ? "bigFont.fnt" : "chatFont.fnt");
        lbl->setScale(scale);
        lbl->setColor(col);
        return lbl;
    }
    auto lbl = CCLabelTTF::create(s, "", std::max(7.f, bold ? (scale * 34.f) : (scale * 20.f)));
    lbl->setColor(col);
    return lbl;
}

static CCLayerColor* makeRectNode(float x, float y, float w, float h, ccColor3B col, GLubyte op = 255) {
    auto n = CCLayerColor::create({col.r, col.g, col.b, op}, std::max(0.6f, w), std::max(0.6f, h));
    n->setPosition({x, y});
    return n;
}

static CCLayerColor* makeRotRectNode(float cx, float cy, float w, float h, float rotDeg, ccColor3B col, GLubyte op = 255) {
    auto n = CCLayerColor::create({col.r, col.g, col.b, op}, std::max(0.6f, w), std::max(0.6f, h));
    n->ignoreAnchorPointForPosition(false);
    n->setAnchorPoint({0.5f, 0.5f});
    n->setPosition({cx, cy});
    n->setRotation(rotDeg);
    return n;
}

static CCNode* makeRoundedBox(float w, float h, ccColor3B bgCol, GLubyte bgOp, ccColor3B borderCol, GLubyte borderOp, float pad = 1.2f) {
    auto root = CCNode::create();
    root->ignoreAnchorPointForPosition(false);
    root->setContentSize({w, h});
    root->setAnchorPoint({0.5f, 0.5f});

    auto bd = CCScale9Sprite::create("square02b_001.png");
    bd->setContentSize({(w + pad * 2.f) * 2.f, (h + pad * 2.f) * 2.f});
    bd->setScale(0.5f);
    bd->setColor(borderCol);
    bd->setOpacity(borderOp);
    bd->setPosition({w * 0.5f, h * 0.5f});
    root->addChild(bd, 0);

    auto bg = CCScale9Sprite::create("square02b_001.png");
    bg->setContentSize({w * 2.f, h * 2.f});
    bg->setScale(0.5f);
    bg->setColor(bgCol);
    bg->setOpacity(bgOp);
    bg->setPosition({w * 0.5f, h * 0.5f});
    root->addChild(bg, 1);

    return root;
}

static void drawNodeBeam(CCNode* parent, float x0, float y0, float x1, float y1, float thick, ccColor3B col, int z, GLubyte op = 255) {
    float dx = x1 - x0, dy = y1 - y0;
    float len = std::hypot(dx, dy);
    if (len <= 0.15f) return;
    parent->addChild(makeRotRectNode((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, len, std::max(0.6f, thick), std::atan2(-dy, dx) * kRadToDeg, col, op), z);
}

// =========================================================
// EMITTER, GROUPS & TRANSFORMS
// =========================================================

struct DecoEmitter {
    std::string out;
    int count = 0;
    int limit = 0;
    bool hitLimit = false;
    bool full() const { return limit > 0 && count >= limit; }
    void push(const std::string& s, bool force = false) {
        if (s.empty()) return;
        if (!force && limit > 0 && count >= limit) { hitLimit = true; return; }
        out += s;
        for (char c : s) if (c == ';') ++count;
    }
};

static void setChannelColor(LevelEditorLayer* ed, int ch, ccColor3B col, bool blending, float op = 1.f) {
    if (!ed || !ed->m_levelSettings || !ed->m_levelSettings->m_effectManager) return;
    if (auto a = ed->m_levelSettings->m_effectManager->getColorAction(ch)) {
        a->m_fromColor = col; a->m_toColor = col;
        a->m_fromOpacity = op; a->m_toOpacity = op;
        a->m_blending = blending;
    }
}

static std::string makeColorTrigger(float x, float y, int ch, ccColor3B col, bool blend, float op, int layer) {
    return fmt::format("1,899,2,{:.0f},3,{:.0f},7,{},8,{},9,{},10,0,17,{},20,{},23,{},35,{:.2f},57,{};",
        x, y, (int)col.r, (int)col.g, (int)col.b, blend ? 1 : 0, layer, ch, op, kDecoGroupTag);
}

static std::string makeRotateTrigger(float x, float y, int targetG, int centerG, int times360, float dur, int layer) {
    return fmt::format("1,1346,2,{:.1f},3,{:.1f},10,{:.1f},20,{},30,0,51,{},68,0,69,{},70,0,71,{},57,{};",
        x, y, dur, layer, targetG, times360, centerG, kDecoGroupTag);
}

static std::string makeMoveTrigger(float x, float y, int targetG, float dx, float dy, float dur, int layer, int ease = 1) {
    return fmt::format("1,901,2,{:.1f},3,{:.1f},10,{:.1f},20,{},28,{:.0f},29,{:.0f},30,{},51,{},57,{};",
        x, y, dur, layer, dx, dy, ease, targetG, kDecoGroupTag);
}

static int parseMaxGroupInSaveStr(const char* s) {
    if (!s) return 0;
    int maxG = 0; const char* p = s;
    while (*p) {
        char* endK = nullptr; long k = std::strtol(p, &endK, 10);
        if (endK == p || *endK != ',') break;
        p = endK + 1; const char* v = p;
        while (*p && *p != ',' && *p != ';') ++p;
        if (k == 51 || k == 71) {
            int g = (int)std::strtol(v, nullptr, 10);
            if (g > maxG && g < 9950) maxG = g;
        } else if (k == 57) {
            const char* q = v;
            while (q < p) {
                char* e = nullptr; long g = std::strtol(q, &e, 10);
                if (e > q && g > maxG && g < 9950) maxG = (int)g;
                if (!e || e >= p) break;
                q = (*e == '.') ? (e + 1) : p;
            }
        }
        if (*p == ',') ++p; else break;
    }
    return maxG;
}

static bool hasGroupInSaveStr(const char* s, int tg) {
    if (!s) return false;
    const char* p = s;
    while (*p) {
        char* endK = nullptr; long k = std::strtol(p, &endK, 10);
        if (endK == p || *endK != ',') break;
        p = endK + 1; const char* v = p;
        while (*p && *p != ',' && *p != ';') ++p;
        if (k == 57) {
            const char* q = v;
            while (q < p) {
                char* e = nullptr; long g = std::strtol(q, &e, 10);
                if (e > q && g == tg) return true;
                if (!e || e >= p) break;
                q = (*e == '.') ? (e + 1) : p;
            }
        }
        if (*p == ',') ++p; else break;
    }
    return false;
}

static int findNextFreeGroupID(LevelEditorLayer* ed) {
    static int s_last = 100;
    int maxUsed = std::max(100, s_last);
    if (ed && ed->m_objects) {
        int chk = 0;
        for (auto* o : CCArrayExt<GameObject*>(ed->m_objects)) {
            if (!o || ++chk > 4000) break;
            auto gs = o->getSaveString(ed);
            if (!gs.empty()) maxUsed = std::max(maxUsed, parseMaxGroupInSaveStr(gs.c_str()));
        }
    }
    int nxt = (maxUsed + 1 > 9500) ? 101 : (maxUsed + 1);
    s_last = nxt; return nxt;
}

struct GroupAllocator { int nextG; int alloc() { int g = nextG++; if (nextG > 9900) nextG = 101; return g; } };
struct ObjTransform { float cx, cy, rotDeg; bool flipX, flipY; };

static CCPoint localToWorld(const ObjTransform& tr, float lx, float ly, float wx = 0.f, float wy = 0.f) {
    float fx = tr.flipX ? -lx : lx, fy = tr.flipY ? -ly : ly;
    float rad = tr.rotDeg * kDegToRad, c = std::cos(rad), sn = std::sin(rad);
    return {tr.cx + fx * c + fy * sn + wx, tr.cy - fx * sn + fy * c + wy};
}

static std::string makeWorldRect(float cx, float cy, float w, float h, float rot, int zL, int zO, int ch, int layer, const char* grp = "99") {
    if (w <= 0.12f || h <= 0.12f) return "";
    return fmt::format("1,211,2,{:.2f},3,{:.2f},6,{:.2f},20,{},21,{},24,{},25,{},128,{:.3f},129,{:.3f},57,{};",
        cx, cy, rot, layer, ch, zL, zO, w / 30.f, h / 30.f, grp);
}

static std::string makeOrientedRect(const ObjTransform& tr, float lx, float ly, float w, float h, float lRot, int zL, int zO, int ch, int layer, float wx = 0.f, float wy = 0.f, const char* grp = "99") {
    if (w <= 0.12f || h <= 0.12f) return "";
    CCPoint wp = localToWorld(tr, lx, ly, wx, wy);
    float r = (tr.flipX != tr.flipY) ? -lRot : lRot;
    return makeWorldRect(wp.x, wp.y, w, h, tr.rotDeg + r, zL, zO, ch, layer, grp);
}

static void emitWorldBeam(DecoEmitter& em, const ObjTransform& tr, float x0, float y0, float x1, float y1, float thick, int zL, int zO, int ch, int layer, const char* grp = "99") {
    float dx = x1 - x0, dy = y1 - y0, len = std::hypot(dx, dy);
    if (len <= 0.15f) return;
    em.push(makeOrientedRect(tr, (x0 + x1) * 0.5f, (y0 + y1) * 0.5f, len, thick, std::atan2(-dy, dx) * kRadToDeg, zL, zO, ch, layer, 0.f, 0.f, grp));
}

// =========================================================
// UNIFIED DRAW TARGET (1:1 IDENTICAL PREVIEW & EDITOR!)
// =========================================================

struct DrawTarget {
    DecoEmitter* em = nullptr;
    ObjTransform tr{};
    float sx = 1.f, sy = 1.f;
    int layer = 6;
    float ox = 0.f, oy = 0.f;

    CCNode* node = nullptr;
    float cardCX = 0.f, cardCY = 0.f, cardScale = 1.f;
    const ColorPalette* pal = nullptr;

    void rect(float lx, float ly, float w, float h, float rot, int zL, int zO, int ch, const char* grp = "99") {
        if (em) {
            em->push(makeOrientedRect(tr, lx * sx, ly * sy, w * sx, h * sy, rot, zL, zO, ch, layer, ox, oy, grp));
        } else if (node && pal) {
            GLubyte op = 255;
            ccColor3B c = getChannelPreviewColor(*pal, ch, op);
            node->addChild(makeRotRectNode(
                cardCX + lx * cardScale, cardCY + ly * cardScale,
                w * cardScale, h * cardScale, rot, c, op
            ), zL * 30 + zO);
        }
    }

    void box(float x0, float x1, float y0, float y1, int zL, int zO, int ch, const char* grp = "99") {
        rect((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, x1 - x0, y1 - y0, 0.f, zL, zO, ch, grp);
    }

    void beam(float x0, float y0, float x1, float y1, float thick, int zL, int zO, int ch, const char* grp = "99") {
        float dx = x1 - x0, dy = y1 - y0, len = std::hypot(dx, dy);
        if (len <= 0.1f) return;
        rect((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, len, thick, std::atan2(-dy, dx) * kRadToDeg, zL, zO, ch, grp);
    }

    void diamond(float lx, float ly, float sz, int zL, int zO, int ch) {
        rect(lx, ly, sz, sz, 45.f, zL, zO, ch);
    }

    void snowflake(float lx, float ly, float r, int zL, int zO, int ch) {
        for (int i = 0; i < 3; ++i)
            rect(lx, ly, r * 2.f, r * 0.18f, i * 60.f, zL, zO, ch);
        for (int i = 0; i < 6; ++i) {
            float a = i * 60.f * kDegToRad;
            float tx = lx + std::cos(a) * r * 0.62f, ty = ly + std::sin(a) * r * 0.62f;
            rect(tx, ty, r * 0.36f, r * 0.15f, -(i * 60.f + 42.f), zL, zO, ch);
            rect(tx, ty, r * 0.36f, r * 0.15f, -(i * 60.f - 42.f), zL, zO, ch);
        }
    }

    void blossom(float lx, float ly, float r, int zL, int zO, int petalCh, int coreCh) {
        for (int i = 0; i < 5; ++i) {
            float a = (i * 72.f - 90.f) * kDegToRad;
            rect(lx + std::cos(a) * r * 0.58f, ly + std::sin(a) * r * 0.58f, r * 0.85f, r * 0.55f, -(i * 72.f - 90.f), zL, zO, petalCh);
        }
        diamond(lx, ly, r * 0.52f, zL, zO + 1, coreCh);
    }

    void gear(float lx, float ly, float r, int teeth, int zL, int zO, int outerCh, int innerCh) {
        float st = 360.f / (float)teeth;
        for (int i = 0; i < teeth; ++i) {
            float a = i * st * kDegToRad;
            rect(lx + std::cos(a) * r * 0.86f, ly + std::sin(a) * r * 0.86f, r * 0.34f, r * 0.28f, -i * st, zL, zO, outerCh);
        }
        for (int i = 0; i < 4; ++i) rect(lx, ly, r * 1.48f, r * 0.72f, i * 45.f, zL, zO, outerCh);
        for (int i = 0; i < 3; ++i) rect(lx, ly, r * 0.68f, r * 0.34f, i * 60.f, zL, zO + 1, innerCh);
    }
};

// =========================================================
// ALL 30 THEMES — UNIFIED BLOCK + TOP + BOTTOM GENERATOR
// =========================================================

static void drawThemeBlock(DrawTarget& d, int themeIdx, int gx, int gy, bool hT, bool hB, bool hL, bool hR, DetailLevel det, bool isPreview) {
    float x0 = hL ? -15.4f : -15.f, x1 = hR ? 15.4f : 15.f;
    float y0 = hB ? -15.4f : -15.f, y1 = hT ? 15.4f : 15.f;
    bool chk = ((gx + gy) & 1) == 0;
    int t = std::clamp(themeIdx, 0, kThemeCount - 1) + 1;

    // 1. Base solid block fill + recessed depth plate
    d.box(x0, x1, y0, y1, 3, 10, 1);
    if (det >= DetailLevel::Medium) {
        d.box(hL ? -15.3f : -12.6f, hR ? 15.3f : 12.6f, hB ? -15.3f : -12.6f, hT ? 15.3f : 12.6f, 3, 11, 2);
    }

    // 2. Soft low-opacity glow along exposed outer rims (NO white blowout!)
    if (det >= DetailLevel::Medium && !isPreview) {
        if (!hT) d.rect((x0+x1)*0.5f, 15.2f, x1-x0+2.f, 5.2f, 0.f, 3, 9, 6);
        if (!hB) d.rect((x0+x1)*0.5f, -15.2f, x1-x0+2.f, 5.2f, 0.f, 3, 9, 6);
        if (!hL) d.rect(-15.2f, (y0+y1)*0.5f, 5.2f, y1-y0+2.f, 0.f, 3, 9, 6);
        if (!hR) d.rect(15.2f, (y0+y1)*0.5f, 5.2f, y1-y0+2.f, 0.f, 3, 9, 6);
    }

    // 3. Theme-specific interior artwork + exposed top/bottom attachments!
    switch (t) {
        case 1: // Amethyst: crystal crowns + diamond sparkles
            d.diamond(-6.5f, 2.5f, 5.6f, 3, 14, 9);
            d.diamond(6.0f, -2.5f, 6.2f, 3, 14, 4);
            d.diamond(0.f, 0.5f, 3.4f, 3, 15, 17);
            if (!isPreview || det >= DetailLevel::Full) {
                d.diamond(-8.f, -7.f, 2.2f, 3, 15, 17);
                d.diamond(8.5f, 7.f, 2.2f, 3, 15, 17);
            }
            if (!hT) {
                d.beam(-7.f, 15.f, -10.f, 23.f, 3.2f, 3, 14, 3);
                d.beam(0.f, 15.f, 0.f, 25.f, 4.2f, 3, 15, 9);
                d.beam(7.f, 15.f, 10.f, 22.5f, 3.0f, 3, 14, 3);
                d.beam(0.f, 15.f, 0.f, 24.5f, 1.5f, 3, 16, 17);
            }
            if (!hB && det >= DetailLevel::Full) {
                d.diamond(-5.f, -17.5f, 3.2f, 3, 14, 3);
                d.diamond(5.5f, -17.f, 2.8f, 3, 14, 8);
            }
            break;

        case 2: // Cosmic: star constellations + orbit dust
            d.snowflake(0.f, 0.f, 8.2f, 3, 14, 9);
            d.diamond(0.f, 0.f, 3.2f, 3, 15, 17);
            d.diamond(-9.f, 7.f, 2.2f, 3, 14, 4);
            d.diamond(9.f, -7.f, 2.2f, 3, 14, 4);
            if (!hT && (chk || isPreview)) {
                d.diamond(-6.f, 21.f, 2.6f, 3, 15, 17);
                d.diamond(7.f, 23.5f, 1.8f, 3, 14, 3);
            }
            break;

        case 3: // Lava: molten cracks + stalactites
            d.beam(-11.f, 4.f, -3.f, -2.f, 2.0f, 3, 14, 3);
            d.beam(-3.f, -2.f, 5.f, 6.f, 2.2f, 3, 14, 4);
            d.beam(5.f, 6.f, 11.f, -3.f, 1.8f, 3, 14, 3);
            d.beam(-3.f, -2.f, 2.f, -9.f, 1.3f, 3, 15, 17);
            if (!hT) {
                d.beam(-8.f, 15.f, -5.f, 19.f, 2.2f, 3, 14, 4);
                d.beam(4.f, 15.f, 7.f, 19.f, 2.0f, 3, 14, 3);
            }
            if (!hB) {
                d.rect(-8.f, -19.5f, 2.4f, 9.f, 0.f, 3, 14, 3);
                d.rect(0.f, -21.f, 2.8f, 12.f, 0.f, 3, 14, 4);
                d.rect(8.f, -18.5f, 2.2f, 7.f, 0.f, 3, 14, 3);
            }
            break;

        case 4: // Ice: crisp snowflakes + hanging icicles
            d.snowflake(0.f, 0.f, 9.2f, 3, 14, 9);
            d.diamond(0.f, 0.f, 3.0f, 3, 15, 17);
            if (!hT) d.box(-14.f, 14.f, 13.5f, 16.5f, 3, 15, 9);
            if (!hB) {
                for (int k = -1; k <= 1; ++k) {
                    float ix = k * 8.5f, len = (k == 0) ? 11.f : 7.5f;
                    d.rect(ix, -15.f - len * 0.5f, 2.6f, len, 0.f, 3, 14, 3);
                    d.rect(ix, -15.f - len * 0.45f, 1.1f, len * 0.9f, 0.f, 3, 15, 17);
                }
            }
            break;

        case 5: // Jungle: grass blades + hanging vines
            d.diamond(-6.f, 2.f, 4.0f, 3, 13, 8);
            d.diamond(6.f, -3.f, 4.0f, 3, 13, 4);
            d.box(-11.f, 11.f, -1.f, 1.f, 3, 12, 8);
            if (!hT) {
                for (int k = -2; k <= 2; ++k)
                    d.beam(k * 5.2f, 15.f, k * 5.2f + ((k & 1) ? 3.5f : -3.5f), 22.f + (std::abs(k) % 2) * 2.5f, 2.1f, 3, 15, (k & 1) ? 4 : 3);
            }
            if (!hB) {
                d.rect(-8.f, -20.5f, 1.8f, 11.f, 0.f, 3, 14, 8);
                d.rect(5.f, -19.5f, 1.6f, 9.f, 0.f, 3, 14, 3);
                d.diamond(-8.f, -25.f, 2.8f, 3, 15, 4);
            }
            break;

        case 6: // Temple: gold pyramid cap + recessed bricks
            d.box(-10.f, 10.f, -7.5f, 7.5f, 3, 13, 8);
            d.box(-7.5f, 7.5f, -5.f, 5.f, 3, 14, 2);
            d.box(-4.5f, 4.5f, -2.5f, 2.5f, 3, 15, 3);
            if (!hT) {
                d.box(-11.f, 11.f, 15.f, 19.f, 3, 14, 3);
                d.box(-7.f, 7.f, 19.f, 22.5f, 3, 15, 4);
                d.box(-3.2f, 3.2f, 22.5f, 25.f, 3, 16, 17);
            }
            break;

        case 7: // Circuit: authentic PCB traces + via nodes
            d.beam(-15.f, 5.f, -4.f, 5.f, 1.8f, 3, 14, 3);
            d.beam(-4.f, 5.f, 2.f, -3.f, 1.8f, 3, 14, 3);
            d.beam(2.f, -3.f, 15.f, -3.f, 1.8f, 3, 14, 3);
            d.beam(-8.f, -15.f, -8.f, -6.f, 1.5f, 3, 14, 8);
            d.box(-6.2f, -1.8f, 2.8f, 7.2f, 3, 15, 4);
            d.box(0.2f, 3.8f, -4.8f, -1.2f, 3, 15, 17);
            d.diamond(-8.f, -6.f, 3.6f, 3, 15, 4);
            if (!hT && chk) d.box(-2.f, 2.f, 15.f, 18.f, 3, 14, 3);
            break;

        case 8: // Castle: stone mortar + crenellations
            d.box(-15.f, 15.f, -0.5f, 0.7f, 3, 13, 5);
            d.box(-5.5f, -4.3f, 0.7f, 14.f, 3, 13, 5);
            d.box(5.5f, 6.7f, -14.f, -0.5f, 3, 13, 5);
            d.box(-3.f, 3.f, -12.f, 12.f, 3, 12, 8); // subtle vertical sheen
            if (!hT) {
                d.box(-12.5f, -5.5f, 15.f, 21.f, 3, 14, 1);
                d.box(-12.5f, -5.5f, 19.6f, 21.f, 3, 15, 3);
                d.box(5.5f, 12.5f, 15.f, 21.f, 3, 14, 1);
                d.box(5.5f, 12.5f, 19.6f, 21.f, 3, 15, 3);
            }
            break;

        case 9: // Candy: diagonal stripes + frosted icing top
            for (int k = -1; k <= 1; ++k)
                d.rect(k * 9.5f, 0.f, 4.2f, 34.f, 26.f, 3, 13, (k == 0) ? 9 : 8);
            if (!hT) {
                d.box(-15.2f, 15.2f, 12.f, 18.5f, 3, 15, 9);
                for (int k = -1; k <= 1; ++k)
                    d.diamond(k * 9.f, 11.f, 6.0f, 3, 15, 9);
            }
            break;

        case 10: // Ocean: layered sine waves + floating bubbles
            for (int row = -1; row <= 1; row += 2) {
                float ry = row * 4.5f;
                d.beam(-14.f, ry, -7.f, ry + 3.2f, 1.8f, 3, 14, 3);
                d.beam(-7.f, ry + 3.2f, 0.f, ry, 1.8f, 3, 14, 4);
                d.beam(0.f, ry, 7.f, ry + 3.2f, 1.8f, 3, 14, 3);
                d.beam(7.f, ry + 3.2f, 14.f, ry, 1.8f, 3, 14, 4);
            }
            if (!hT) {
                d.diamond(-6.f, 20.5f, 3.4f, 3, 15, 9);
                d.diamond(6.f, 22.8f, 2.4f, 3, 15, 4);
            }
            break;

        case 11: // Industrial: bold hazard diagonal stripes + rivets
            for (int k = -2; k <= 2; ++k)
                d.rect(k * 7.2f, 0.f, 3.4f, 32.f, 30.f, 3, 13, (k % 2 == 0) ? 3 : 5);
            d.box(-13.f, 13.f, -10.f, -8.2f, 3, 14, 3);
            d.box(-13.f, 13.f, 8.2f, 10.f, 3, 14, 3);
            d.diamond(-10.f, 0.f, 3.2f, 3, 15, 17);
            d.diamond(10.f, 0.f, 3.2f, 3, 15, 17);
            if (!hT) d.box(-15.f, 15.f, 15.f, 17.5f, 3, 14, 3);
            break;

        case 12: // Sakura: 5-petal blossom + drifting petals
            d.blossom(0.f, -0.5f, 7.5f, 3, 14, 9, 4);
            if (!hT) {
                d.diamond(-8.f, 20.f, 3.2f, 3, 15, 9);
                d.diamond(7.f, 22.5f, 2.4f, 3, 15, 3);
            }
            break;

        case 13: // Desert: sandstone strata + sun diamond
            d.box(-15.f, 15.f, 5.f, 6.2f, 3, 12, 8);
            d.box(-15.f, 15.f, -6.2f, -5.f, 3, 12, 8);
            d.diamond(0.f, 0.f, 9.0f, 3, 13, 3);
            d.diamond(0.f, 0.f, 5.2f, 3, 14, 2);
            d.diamond(0.f, 0.f, 2.6f, 3, 15, 17);
            if (!hT) d.beam(-12.f, 15.f, 0.f, 19.f, 2.6f, 3, 14, 3);
            if (!hT) d.beam(0.f, 19.f, 12.f, 15.f, 2.6f, 3, 14, 3);
            break;

        case 14: // Toxic: acid bubbles + spiked crown + slime drips
            d.diamond(-6.5f, 3.f, 5.2f, 3, 14, 4);
            d.diamond(6.5f, -3.f, 4.4f, 3, 14, 3);
            d.diamond(0.f, 0.f, 2.8f, 3, 15, 17);
            if (!hT) {
                d.beam(-7.f, 15.f, -7.f, 21.f, 2.8f, 3, 14, 3);
                d.beam(0.f, 15.f, 0.f, 23.5f, 3.6f, 3, 15, 4);
                d.beam(7.f, 15.f, 7.f, 20.f, 2.6f, 3, 14, 3);
                d.diamond(-7.f, 23.5f, 2.4f, 3, 15, 17);
            }
            if (!hB) {
                d.rect(-6.f, -19.5f, 2.6f, 9.f, 0.f, 3, 14, 3);
                d.rect(4.f, -21.f, 3.0f, 12.f, 0.f, 3, 14, 4);
                d.diamond(4.f, -26.f, 3.0f, 3, 15, 17);
            }
            break;

        case 15: // Steampunk: toothed brass gear + rivets
            d.gear(0.f, 0.f, 9.4f, 8, 3, 14, 3, 11);
            d.diamond(0.f, 0.f, 3.0f, 3, 16, 4);
            d.diamond(-10.5f, 10.5f, 2.2f, 3, 15, 9);
            d.diamond(10.5f, -10.5f, 2.2f, 3, 15, 9);
            if (!hT) d.box(-14.f, 14.f, 15.f, 17.5f, 3, 14, 8);
            break;

        case 16: // Void: nested rotated concentric squares (fixing Void!)
            d.diamond(0.f, 0.f, 15.2f, 3, 13, 3);
            d.diamond(0.f, 0.f, 12.0f, 3, 14, 11);
            d.diamond(0.f, 0.f, 8.2f, 3, 15, 8);
            d.diamond(0.f, 0.f, 5.2f, 3, 16, 11);
            d.diamond(0.f, 0.f, 2.8f, 3, 17, 17);
            if (!hT && chk) d.diamond(0.f, 21.f, 2.8f, 3, 15, 8);
            break;

        case 17: // Neon: dual cyan & magenta diagonal slashes
            d.rect(-6.f, 0.f, 2.8f, 26.f, 24.f, 3, 14, 3);
            d.rect(-0.5f, 0.f, 2.4f, 26.f, 24.f, 3, 14, 8);
            d.rect(5.5f, 0.f, 2.8f, 26.f, 24.f, 3, 14, 3);
            if (!hT) d.box(-15.f, 15.f, 15.f, 17.2f, 3, 15, 8);
            break;

        case 18: // Snow: thick scalloped fluffy drift + gloss sheen
            d.rect(-4.f, 0.f, 4.0f, 26.f, 12.f, 3, 12, 8);
            d.rect(5.f, 0.f, 2.8f, 26.f, 12.f, 3, 12, 9);
            if (!hT) {
                d.box(-15.4f, 15.4f, 12.5f, 20.5f, 3, 15, 9);
                d.diamond(-9.f, 20.f, 6.2f, 3, 15, 9);
                d.diamond(0.f, 21.5f, 7.6f, 3, 15, 9);
                d.diamond(9.f, 20.f, 6.2f, 3, 15, 9);
            }
            if (!hB) {
                d.diamond(-6.f, -16.8f, 3.6f, 3, 14, 3);
                d.diamond(6.f, -16.8f, 3.6f, 3, 14, 3);
            }
            break;

        case 19: // Blood: jagged spikes top + slash marks + crimson drips
            for (int k = -1; k <= 1; ++k)
                d.rect(k * 7.8f, 0.f, 2.4f, 28.f, 22.f, 3, 14, (k == 0) ? 4 : 3);
            if (!hT) {
                for (int k = -1; k <= 1; ++k)
                    d.beam(k * 9.f - 2.f, 15.f, k * 9.f + 1.5f, 23.5f, 2.6f, 3, 15, 3);
            }
            if (!hB) {
                d.rect(-8.f, -19.5f, 2.2f, 9.f, 0.f, 3, 14, 3);
                d.rect(3.f, -21.f, 2.5f, 12.f, 0.f, 3, 14, 8);
            }
            break;

        case 20: // Forest: lush moss cap + fireflies + roots
            d.diamond(-7.f, 4.f, 2.6f, 3, 14, 4);
            d.diamond(6.f, -3.f, 2.6f, 3, 14, 9);
            d.diamond(1.f, 2.f, 1.8f, 3, 15, 17);
            if (!hT) {
                d.box(-15.2f, 15.2f, 12.f, 18.f, 3, 14, 8);
                for (int k = -2; k <= 2; ++k)
                    d.beam(k * 5.6f, 17.f, k * 5.6f + 1.5f, 22.5f, 2.0f, 3, 15, 4);
            }
            if (!hB) {
                d.beam(-6.f, -15.f, -9.f, -22.f, 1.8f, 3, 14, 8);
                d.beam(5.f, -15.f, 8.f, -21.f, 1.8f, 3, 14, 8);
            }
            break;

        case 21: // Gothic: arched cathedral window + top cross
            d.box(-9.f, -7.2f, -12.f, 4.f, 3, 14, 3);
            d.box(7.2f, 9.f, -12.f, 4.f, 3, 14, 3);
            d.beam(-8.f, 4.f, 0.f, 10.5f, 2.0f, 3, 14, 3);
            d.beam(8.f, 4.f, 0.f, 10.5f, 2.0f, 3, 14, 3);
            d.box(-6.8f, 6.8f, -11.5f, 3.8f, 3, 12, 8);
            d.box(-0.7f, 0.7f, -11.5f, 9.f, 3, 15, 3);
            if (!hT) {
                d.box(-1.2f, 1.2f, 15.f, 26.f, 3, 15, 3);
                d.box(-5.2f, 5.2f, 20.6f, 22.8f, 3, 15, 3);
            }
            break;

        case 22: // Matrix: falling green digital rain bars
            for (int k = -2; k <= 2; ++k) {
                float lx = k * 5.2f;
                float top = 11.f - ((std::abs(k * 7 + gx * 3)) % 8);
                float bot = -11.f + ((std::abs(k * 5 + gy)) % 6);
                d.box(lx - 1.1f, lx + 1.1f, bot, top, 3, 14, (k & 1) ? 8 : 3);
                d.box(lx - 1.1f, lx + 1.1f, bot, bot + 2.4f, 3, 15, 17);
            }
            break;

        case 23: // Sunset: glowing peaks + gradient sun bar
            d.box(-14.f, 14.f, -12.f, -5.f, 3, 12, 8);
            d.beam(-11.f, -10.f, 0.f, 6.f, 2.6f, 3, 14, 3);
            d.beam(0.f, 6.f, 11.f, -10.f, 2.6f, 3, 14, 3);
            d.diamond(0.f, -2.f, 5.2f, 3, 15, 4);
            d.diamond(0.f, -2.f, 2.4f, 3, 16, 17);
            if (!hT) d.box(-15.f, 15.f, 15.f, 16.8f, 3, 15, 4);
            break;

        case 24: // Crypt: pale stone crosses + mossy fissures
            d.box(-1.6f, 1.6f, -9.f, 8.f, 3, 14, 8);
            d.box(-6.5f, 6.5f, 1.f, 4.0f, 3, 14, 3);
            d.beam(-12.f, -12.f, -5.f, -6.f, 1.2f, 3, 13, 4);
            if (!hT) {
                for (int k = -1; k <= 1; k += 2)
                    d.beam(k * 7.f, 15.f, k * 7.f + k * 2.f, 20.5f, 2.0f, 3, 14, 3);
            }
            break;

        case 25: // Cloudy: lush scalloped white clouds on top
            d.box(-14.f, 14.f, -8.f, -6.f, 3, 12, 8);
            if (!hT) {
                d.box(-15.4f, 15.4f, 13.f, 19.f, 3, 15, 9);
                d.diamond(-9.5f, 19.5f, 7.6f, 3, 15, 9);
                d.diamond(0.f, 22.f, 9.2f, 3, 15, 9);
                d.diamond(9.5f, 19.5f, 7.6f, 3, 15, 9);
            }
            break;

        case 26: // Honey: honeycomb rings + amber drops
            d.gear(-6.5f, 2.f, 5.2f, 6, 3, 14, 3, 11);
            d.gear(6.5f, -3.f, 5.2f, 6, 3, 14, 8, 11);
            d.diamond(-6.5f, 2.f, 2.4f, 3, 15, 4);
            if (!hT) d.box(-15.f, 15.f, 13.5f, 17.5f, 3, 15, 3);
            if (!hB) {
                d.rect(-6.f, -19.f, 3.2f, 8.f, 0.f, 3, 14, 3);
                d.diamond(-6.f, -22.5f, 3.6f, 3, 15, 4);
            }
            break;

        case 27: // Retro: dual glowing pixel X crosses
            d.beam(-10.f, 6.f, -2.f, -2.f, 2.4f, 3, 14, 3);
            d.beam(-10.f, -2.f, -2.f, 6.f, 2.4f, 3, 14, 3);
            d.beam(2.f, 2.f, 10.f, -6.f, 2.4f, 3, 14, 8);
            d.beam(2.f, -6.f, 10.f, 2.f, 2.4f, 3, 14, 8);
            d.diamond(-6.f, 2.f, 2.2f, 3, 15, 17);
            d.diamond(6.f, -2.f, 2.2f, 3, 15, 17);
            break;

        case 28: // Marble: gold-veined diagonal satin stone
            d.beam(-14.f, -12.f, 10.f, 12.f, 2.0f, 3, 13, 9);
            d.beam(-8.f, 14.f, 14.f, -6.f, 1.4f, 3, 14, 3);
            d.beam(-14.f, 4.f, 2.f, -12.f, 1.1f, 3, 13, 4);
            if (!hT) d.box(-15.2f, 15.2f, 14.f, 17.5f, 3, 15, 3);
            break;

        case 29: // Thunder: jagged electric lightning bolt!
            d.beam(4.f, 13.f, -4.f, 1.f, 3.2f, 3, 14, 3);
            d.beam(-4.f, 1.f, 3.f, 1.f, 2.8f, 3, 14, 4);
            d.beam(3.f, 1.f, -5.f, -13.f, 3.0f, 3, 14, 3);
            d.beam(3.f, 11.f, -3.f, 1.5f, 1.2f, 3, 15, 17);
            d.beam(2.f, 0.5f, -4.f, -11.f, 1.2f, 3, 15, 17);
            if (!hT && chk) d.diamond(2.f, 20.f, 2.8f, 3, 15, 17);
            break;

        case 30: // Royal: ornate crown peak + fluted palace arch
        default:
            d.box(-8.5f, -6.2f, -11.f, 7.f, 3, 14, 3);
            d.box(6.2f, 8.5f, -11.f, 7.f, 3, 14, 3);
            d.box(-6.2f, 6.2f, 5.f, 7.5f, 3, 14, 3);
            d.diamond(0.f, -2.5f, 6.2f, 3, 15, 4);
            d.diamond(0.f, -2.5f, 2.8f, 3, 16, 17);
            if (!hT) {
                d.box(-10.f, 10.f, 15.f, 19.f, 3, 14, 3);
                d.beam(-9.f, 18.f, -11.f, 24.f, 2.6f, 3, 15, 3);
                d.beam(0.f, 18.f, 0.f, 25.5f, 3.2f, 3, 15, 4);
                d.beam(9.f, 18.f, 11.f, 24.f, 2.6f, 3, 15, 3);
                d.diamond(0.f, 26.f, 3.0f, 3, 16, 17);
            }
            break;
    }

    // 4. Crisp exposed silhouette rims + corner rivets on Ultra
    if (!hT) {
        d.box(x0, x1, 13.6f, 15.f, 3, 18, 3);
        d.box(x0, x1, 14.3f, 15.f, 3, 19, 17);
    }
    if (!hB) {
        d.box(x0, x1, -15.f, -13.6f, 3, 18, 3);
        d.box(x0, x1, -15.f, -14.3f, 3, 19, 4);
    }
    if (!hL) {
        d.box(-15.f, -13.6f, y0, y1, 3, 18, 3);
        d.box(-15.f, -14.3f, y0, y1, 3, 19, 4);
    }
    if (!hR) {
        d.box(13.6f, 15.f, y0, y1, 3, 18, 3);
        d.box(14.3f, 15.f, y0, y1, 3, 19, 4);
    }
    if (det == DetailLevel::Ultra && !isPreview) {
        if (!hT && !hL) d.diamond(-12.f, 12.f, 2.0f, 3, 20, 17);
        if (!hT && !hR) d.diamond(12.f, 12.f, 2.0f, 3, 20, 17);
        if (!hB && !hL) d.diamond(-12.f, -12.f, 2.0f, 3, 20, 4);
        if (!hB && !hR) d.diamond(12.f, -12.f, 2.0f, 3, 20, 4);
    }
}

// =========================================================
// GAMEPLAY OBJECT CLASSIFICATION + TRUE COLORS!
// =========================================================

// Returns solid channel (20..28) and soft glow channel (30..36)
struct GameplayColor { int solidCh; int glowCh; };

static GameplayColor getOrbColor(int id) {
    switch (id) {
        case 36:   return {20, 30}; // Yellow Orb
        case 141:  return {21, 31}; // Pink Orb
        case 1333: return {22, 32}; // Red Orb
        case 84:   return {23, 33}; // Blue Orb
        case 1022: return {24, 34}; // Green Orb
        case 1330: return {27, 35}; // Black Orb (dark core + violet glow)
        case 1704: return {24, 34}; // Dash Green
        case 1751: return {21, 31}; // Dash Pink
        case 3004: return {25, 35}; // Spider Orb
        case 1594: return {28, 33}; // Trigger Orb
        default:   return {0, 0};
    }
}

static GameplayColor getPadColor(int id) {
    switch (id) {
        case 35:   return {20, 30}; // Yellow Pad
        case 140:  return {21, 31}; // Pink Pad
        case 67:   return {23, 33}; // Blue Pad
        case 1332: return {22, 32}; // Red Pad
        case 3005: return {25, 35}; // Spider Pad
        default:   return {0, 0};
    }
}

// Returns kind: 0=none, 1=tall gamemode/speed/teleport, 2=med gravity/mirror/size/dual
static int getPortalInfo(int id, GameplayColor& colOut) {
    switch (id) {
        case 12:   colOut = {24, 34}; return 1; // Cube (Green)
        case 13:   colOut = {21, 31}; return 1; // Ship (Pink)
        case 47:   colOut = {22, 32}; return 1; // Ball (Red)
        case 111:  colOut = {26, 36}; return 1; // UFO (Amber)
        case 660:  colOut = {23, 33}; return 1; // Wave (Cyan)
        case 745:  colOut = {28, 33}; return 1; // Robot (Silver/Ice)
        case 1331: colOut = {25, 35}; return 1; // Spider (Purple)
        case 1933: colOut = {20, 30}; return 1; // Swing (Gold)
        case 10:   colOut = {23, 33}; return 2; // Gravity Normal (Blue)
        case 11:   colOut = {20, 30}; return 2; // Gravity Invert (Yellow)
        case 2926: colOut = {24, 34}; return 2; // Gravity Toggle (Green)
        case 45:   colOut = {26, 36}; return 2; // Mirror Normal (Orange)
        case 46:   colOut = {23, 33}; return 2; // Mirror Flip (Blue)
        case 99:   colOut = {24, 34}; return 2; // Normal Size (Green)
        case 101:  colOut = {21, 31}; return 2; // Mini Size (Pink)
        case 286:  colOut = {20, 30}; return 2; // Dual ON (Yellow)
        case 287:  colOut = {23, 33}; return 2; // Dual OFF (Blue)
        case 200:  colOut = {26, 36}; return 3; // Speed 0.5x (Orange)
        case 201:  colOut = {23, 33}; return 3; // Speed 1x (Blue)
        case 202:  colOut = {24, 34}; return 3; // Speed 2x (Green)
        case 203:  colOut = {21, 31}; return 3; // Speed 3x (Pink)
        case 1334: colOut = {22, 32}; return 3; // Speed 4x (Red)
        case 747:  colOut = {23, 33}; return 1; // Teleport Blue
        case 749:  colOut = {26, 36}; return 1; // Teleport Orange
        default:   colOut = {0, 0}; return 0;
    }
}

static bool isSawObject(GameObject* obj) {
    if (!obj) return false;
    GameplayColor gc;
    if (getOrbColor(obj->m_objectID).solidCh != 0) return false;
    if (getPadColor(obj->m_objectID).solidCh != 0) return false;
    if (getPortalInfo(obj->m_objectID, gc) != 0) return false;
    int id = obj->m_objectID;
    return id == 88 || id == 89 || id == 98 || obj->m_objectType == GameObjectType::AnimatedHazard || obj->m_objectRadius > 0.f;
}

static void hideOriginalObject(GameObject* obj) {
    if (!obj) return;
    obj->m_isHide = true; obj->setOpacity(0); obj->setVisible(false);
}

// =========================================================
// DETAILED SPIKE, SLOPE, SAW, ORB, PAD & PORTAL DECO
// =========================================================

static void appendSpikeDeco(DecoEmitter& em, const ObjTransform& tr, float rawW, float rawH, DetailLevel det, bool extrude3D, int layer) {
    float w = rawW + 0.5f, h = rawH + 0.5f, hw = w * 0.5f, hh = h * 0.5f;

    if (extrude3D) {
        int s = 6; float sdy = h / (float)s;
        for (int i = 0; i < s - 1 && !em.full(); ++i) {
            float y0 = -hh + i * sdy, y1 = y0 + sdy;
            float shw = hw * ((hh - y1) / h);
            em.push(makeOrientedRect(tr, 0.f, (y0 + y1) * 0.5f, shw * 2.f + 0.1f, sdy + 0.35f, 0.f, 1, 5, 5, layer, 4.f, -4.f));
        }
    }

    int strips = (det == DetailLevel::Minimal) ? 8 : ((det == DetailLevel::Ultra) ? 18 : 13);
    float dy = h / (float)strips;
    for (int i = 0; i < strips - 1 && !em.full(); ++i) {
        float y0 = -hh + i * dy, y1 = y0 + dy;
        float shw = hw * ((hh - y1) / h);
        int ch = (i < strips / 3) ? 2 : ((i > (strips * 2) / 3) ? 1 : 11);
        em.push(makeOrientedRect(tr, 0.f, (y0 + y1) * 0.5f, shw * 2.f + 0.15f, dy + 0.36f, 0.f, 3, 24, ch, layer));
    }

    float oxL = -hw + 0.45f, oxR = hw - 0.45f, oyB = -hh + 0.45f, oyT = hh - 0.45f;
    // Soft low-opacity single halo (no chalky blob!)
    if (det >= DetailLevel::Medium) {
        emitWorldBeam(em, tr, oxL, oyB, 0.f, oyT, 3.6f, 3, 22, 6, layer);
        emitWorldBeam(em, tr, oxR, oyB, 0.f, oyT, 3.6f, 3, 22, 6, layer);
        emitWorldBeam(em, tr, oxL, oyB, oxR, oyB, 3.6f, 3, 22, 6, layer);
    }
    emitWorldBeam(em, tr, oxL, oyB, 0.f, oyT, 1.45f, 3, 27, 3, layer);
    emitWorldBeam(em, tr, oxR, oyB, 0.f, oyT, 1.45f, 3, 27, 3, layer);
    emitWorldBeam(em, tr, oxL, oyB, oxR, oyB, 1.55f, 3, 27, 3, layer);
    emitWorldBeam(em, tr, oxL, oyB, 0.f, oyT, 0.65f, 3, 28, 17, layer);
    em.push(makeOrientedRect(tr, 0.f, oyT - 0.2f, 2.0f, 2.0f, 45.f, 3, 29, 17, layer));

    if (det >= DetailLevel::Full) {
        float sc = 0.52f, cy = -hh * 0.19f;
        float ixL = -hw * sc, ixR = hw * sc, iyB = cy - hh * sc, iyT = cy + hh * sc;
        emitWorldBeam(em, tr, ixL, iyB, 0.f, iyT, 0.95f, 3, 26, 4, layer);
        emitWorldBeam(em, tr, ixR, iyB, 0.f, iyT, 0.95f, 3, 26, 4, layer);
        emitWorldBeam(em, tr, ixL, iyB, ixR, iyB, 0.95f, 3, 26, 3, layer);
        em.push(makeOrientedRect(tr, 0.f, -hh * 0.36f, 3.0f, 3.0f, 45.f, 3, 28, 4, layer));
        for (int k = -1; k <= 1; ++k) {
            float hx = k * (w * 0.18f);
            emitWorldBeam(em, tr, hx - 1.1f, -hh + 1.0f, hx + 1.1f, -hh + 3.6f, 0.65f, 3, 28, 4, layer);
        }
        if (det == DetailLevel::Ultra)
            emitWorldBeam(em, tr, 0.f, iyT, 0.f, oyT - 2.f, 0.6f, 3, 28, 17, layer);
    }
}

static void appendSlopeDeco(DecoEmitter& em, const ObjTransform& tr, float rawW, float rawH, DetailLevel det, bool extrude3D, int layer) {
    float w = rawW + 0.5f, h = rawH + 0.5f, hw = w * 0.5f, hh = h * 0.5f;

    if (extrude3D) {
        int s = 6; float sdy = h / (float)s;
        for (int i = 0; i < s - 1 && !em.full(); ++i) {
            float y0 = -hh + i * sdy, y1 = y0 + sdy;
            float xH = -hw + w * ((y1 + hh) / h);
            em.push(makeOrientedRect(tr, (xH + hw) * 0.5f, (y0 + y1) * 0.5f, (hw - xH) + 0.15f, sdy + 0.35f, 0.f, 1, 5, 5, layer, 4.f, -4.f));
        }
    }

    int strips = (det == DetailLevel::Minimal) ? 8 : ((det == DetailLevel::Ultra) ? 16 : 12);
    float dy = h / (float)strips;
    for (int i = 0; i < strips - 1 && !em.full(); ++i) {
        float y0 = -hh + i * dy, y1 = y0 + dy;
        float xH = -hw + w * ((y1 + hh) / h);
        em.push(makeOrientedRect(tr, (xH + hw) * 0.5f, (y0 + y1) * 0.5f, (hw - xH) + 0.25f, dy + 0.35f, 0.f, 3, 20, (i % 3 == 1) ? 2 : 1, layer));
    }

    float xL = -hw + 0.45f, xR = hw - 0.45f, yB = -hh + 0.45f, yT = hh - 0.45f;
    if (det >= DetailLevel::Medium)
        emitWorldBeam(em, tr, xL, yB, xR, yT, 4.2f, 3, 18, 6, layer);
    emitWorldBeam(em, tr, xL, yB, xR, yT, 1.7f, 3, 22, 3, layer);
    emitWorldBeam(em, tr, xL, yB, xR, yT, 0.7f, 3, 23, 17, layer);
    emitWorldBeam(em, tr, xL, yB, xR, yB, 1.4f, 3, 22, 3, layer);
    emitWorldBeam(em, tr, xR, yB, xR, yT, 1.4f, 3, 22, 3, layer);

    if (det >= DetailLevel::Full) {
        // Internal diagonal bracing + core jewel + rivets
        emitWorldBeam(em, tr, -hw * 0.05f, -hh + 2.5f, hw - 2.5f, hh * 0.05f, 1.0f, 3, 24, 3, layer);
        emitWorldBeam(em, tr, hw * 0.25f, -hh + 2.5f, hw - 2.5f, -hh * 0.25f, 0.85f, 3, 24, 4, layer);
        em.push(makeOrientedRect(tr, hw * 0.44f, -hh * 0.36f, 4.6f, 4.6f, 45.f, 3, 25, 3, layer));
        em.push(makeOrientedRect(tr, hw * 0.44f, -hh * 0.36f, 2.2f, 2.2f, 45.f, 3, 26, 17, layer));
        em.push(makeOrientedRect(tr, hw * 0.76f, hh * 0.45f, 1.9f, 1.9f, 45.f, 3, 26, 17, layer));
        em.push(makeOrientedRect(tr, -hw * 0.45f, -hh * 0.76f, 1.9f, 1.9f, 45.f, 3, 26, 17, layer));
    }
}

// Sharp hollow metallic turbine sawblade (NO white additive blob center!)
static void appendSawDeco(DecoEmitter& em, const ObjTransform& tr, float radius, DetailLevel det, GroupAllocator& ga, int sawIdx, int layer) {
    float r = std::max(10.f, radius * 1.02f);
    int gRot = ga.alloc(), gPiv = ga.alloc();
    std::string grp = fmt::format("{}.{}", kDecoGroupTag, gRot);
    std::string grpPiv = fmt::format("{}.{}.{}", kDecoGroupTag, gRot, gPiv);
    const char* gp = grp.c_str();

    // 1. Hollow outer rim ring (16 thin crisp segments, NOT giant overlapping squares)
    int segs = (det == DetailLevel::Ultra) ? 20 : 14;
    float rimR = r * 0.74f, dt = (2.f * kPi) / (float)segs;
    for (int i = 0; i < segs && !em.full(); ++i) {
        float a = i * dt, rot = -(a * kRadToDeg + 90.f);
        float px = std::cos(a) * rimR, py = std::sin(a) * rimR;
        float len = rimR * dt * 1.15f;
        em.push(makeOrientedRect(tr, px, py, len, r * 0.14f, rot, 3, 22, 1, layer, 0.f, 0.f, gp));
        em.push(makeOrientedRect(tr, px, py, len * 1.05f, 1.3f, rot, 3, 25, 3, layer, 0.f, 0.f, gp));
    }

    // 2. Sharp angled sawtooth blades around outer perimeter
    int teeth = (r <= 22.f) ? 8 : ((det == DetailLevel::Ultra) ? 14 : 10);
    float tStep = (2.f * kPi) / (float)teeth;
    for (int i = 0; i < teeth && !em.full(); ++i) {
        float a0 = i * tStep;
        float aTip = a0 + tStep * 0.34f;
        float aNext = a0 + tStep * 0.85f;
        float x0 = std::cos(a0) * rimR, y0 = std::sin(a0) * rimR;
        float xt = std::cos(aTip) * (r * 1.04f), yt = std::sin(aTip) * (r * 1.04f);
        float x1 = std::cos(aNext) * rimR, y1 = std::sin(aNext) * rimR;
        emitWorldBeam(em, tr, x0, y0, xt, yt, 2.2f, 3, 24, 3, layer, gp);
        emitWorldBeam(em, tr, xt, yt, x1, y1, 1.5f, 3, 24, 4, layer, gp);
        emitWorldBeam(em, tr, x0, y0, xt, yt, 0.7f, 3, 26, 17, layer, gp);
    }

    // 3. Dark inner hub ring + crisp rotating turbine spokes
    float coreR = r * 0.56f;
    for (int i = 0; i < 6; ++i)
        em.push(makeOrientedRect(tr, 0.f, 0.f, coreR * 1.85f, coreR * 0.90f, i * 30.f, 3, 21, 11, layer, 0.f, 0.f, gp));
    int spokes = (det >= DetailLevel::Full) ? 6 : 4;
    for (int i = 0; i < spokes; ++i) {
        float ang = i * (360.f / (float)spokes) + 18.f;
        em.push(makeOrientedRect(tr, 0.f, 0.f, coreR * 1.88f, 1.6f, ang, 3, 26, 3, layer, 0.f, 0.f, gp));
    }
    em.push(makeOrientedRect(tr, 0.f, 0.f, r * 0.28f, r * 0.28f, 45.f, 3, 27, 4, layer, 0.f, 0.f, gp));
    em.push(makeOrientedRect(tr, 0.f, 0.f, r * 0.14f, r * 0.14f, 45.f, 3, 28, 17, layer, 0.f, 0.f, grpPiv.c_str()));

    em.push(makeRotateTrigger(std::max(0.f, tr.cx - 350.f), tr.cy + 12.f, gRot, gPiv, (sawIdx % 2 == 0) ? 160 : -160, 280.f, layer));
}

// Crisp hollow color-matched Orb halo (NO solid white blob!)
static void appendOrbDeco(DecoEmitter& em, float cx, float cy, int objID, float scale, DetailLevel det, GroupAllocator& ga, int layer) {
    GameplayColor gc = getOrbColor(objID);
    int ch = gc.solidCh ? gc.solidCh : 3;
    int gCh = gc.glowCh ? gc.glowCh : 6;
    bool isBlack = (objID == 1330);
    int rimCh = isBlack ? 28 : ch;

    float r = 17.5f * std::max(0.5f, scale);
    int gOut = ga.alloc(), gIn = ga.alloc(), gPiv = ga.alloc();
    std::string grpO = fmt::format("{}.{}", kDecoGroupTag, gOut);
    std::string grpI = fmt::format("{}.{}", kDecoGroupTag, gIn);
    std::string grpP = fmt::format("{}.{}.{}.{}", kDecoGroupTag, gOut, gIn, gPiv);

    // Outer hollow segmented ring (exact orb color!)
    int segs = (det == DetailLevel::Ultra) ? 12 : 8;
    float dt = (2.f * kPi) / (float)segs;
    for (int i = 0; i < segs && !em.full(); ++i) {
        float a = i * dt, px = cx + std::cos(a) * r, py = cy + std::sin(a) * r;
        float rot = -(a * kRadToDeg + 90.f), len = r * dt * 0.68f;
        if (det >= DetailLevel::Medium)
            em.push(makeWorldRect(px, py, len * 1.15f, 3.6f, rot, 3, 21, gCh, layer, grpO.c_str()));
        em.push(makeWorldRect(px, py, len, 1.45f, rot, 3, 24, rimCh, layer, grpO.c_str()));
    }

    // 4 crisp corner reticle diamonds
    for (int i = 0; i < 4; ++i) {
        float a = i * 90.f * kDegToRad;
        em.push(makeWorldRect(cx + std::cos(a) * (r + 4.8f), cy + std::sin(a) * (r + 4.8f), 3.4f, 3.4f, 45.f, 3, 26, rimCh, layer, grpO.c_str()));
    }

    // Counter-rotating inner micro-arcs
    if (det >= DetailLevel::Full) {
        float ri = r * 0.72f;
        for (int i = 0; i < 4; ++i) {
            float a = (i * 90.f + 45.f) * kDegToRad;
            em.push(makeWorldRect(cx + std::cos(a) * ri, cy + std::sin(a) * ri, 5.2f, 1.0f, -(i * 90.f + 135.f), 3, 25, rimCh, layer, grpI.c_str()));
        }
    }

    // Only draw inner colored sphere if user chose to hide original orb
    if (g_cfg.hideOrbs) {
        for (int i = 0; i < 3; ++i)
            em.push(makeWorldRect(cx, cy, r * 0.88f, r * 0.44f, i * 60.f, 3, 22, ch, layer, grpO.c_str()));
        em.push(makeWorldRect(cx, cy, r * 0.36f, r * 0.36f, 45.f, 3, 23, isBlack ? 28 : 17, layer, grpO.c_str()));
    }

    em.push(makeWorldRect(cx, cy, 0.9f, 0.9f, 0.f, -3, -50, 11, layer, grpP.c_str()));
    em.push(makeRotateTrigger(std::max(0.f, cx - 350.f), cy + 16.f, gOut, gPiv, 90, 220.f, layer));
    if (det >= DetailLevel::Full)
        em.push(makeRotateTrigger(std::max(0.f, cx - 350.f), cy + 32.f, gIn, gPiv, -140, 220.f, layer));
}

// Color-matched Jump Pad deco!
static void appendPadDeco(DecoEmitter& em, const ObjTransform& tr, int objID, float scaleX, DetailLevel det, int layer) {
    GameplayColor gc = getPadColor(objID);
    int ch = gc.solidCh ? gc.solidCh : 20;
    int gCh = gc.glowCh ? gc.glowCh : 30;
    float hw = 15.f * std::max(0.5f, scaleX);

    // Subtle upward bloom beam + solid dark beveled base + bright color top bar
    if (det >= DetailLevel::Medium)
        em.push(makeOrientedRect(tr, 0.f, -5.f, hw * 1.9f, 9.f, 0.f, 3, 20, gCh, layer));
    em.push(makeOrientedRect(tr, 0.f, -12.f, hw * 2.15f, 4.2f, 0.f, 3, 23, 11, layer));
    em.push(makeOrientedRect(tr, 0.f, -11.f, hw * 2.05f, 2.2f, 0.f, 3, 24, ch, layer));
    em.push(makeOrientedRect(tr, 0.f, -10.f, hw * 1.65f, 0.9f, 0.f, 3, 25, 17, layer));

    // Side anchor caps
    em.push(makeOrientedRect(tr, -hw, -10.5f, 3.4f, 3.4f, 45.f, 3, 26, ch, layer));
    em.push(makeOrientedRect(tr, hw, -10.5f, 3.4f, 3.4f, 45.f, 3, 26, ch, layer));

    // Crisp upward energy chevrons showing bounce direction!
    if (det >= DetailLevel::Full) {
        for (int k = 0; k < 2; ++k) {
            float cy = -5.5f + k * 5.2f, cw = hw * (0.55f - k * 0.14f);
            emitWorldBeam(em, tr, -cw, cy - 2.2f, 0.f, cy + 1.8f, 1.3f, 3, 26, ch, layer);
            emitWorldBeam(em, tr, cw, cy - 2.2f, 0.f, cy + 1.8f, 1.3f, 3, 26, ch, layer);
        }
    }
}

// Hollow, crisp, color-matched Portal gate (NO blown-out white interior!)
static void appendPortalDeco(DecoEmitter& em, const ObjTransform& tr, int objID, int portalKind, float scaleY, DetailLevel det, GroupAllocator& ga, int layer) {
    GameplayColor gc;
    getPortalInfo(objID, gc);
    int ch = gc.solidCh ? gc.solidCh : 3;
    int gCh = gc.glowCh ? gc.glowCh : 6;

    bool isTall = (portalKind == 1 || portalKind == 3);
    float hh = (isTall ? 43.f : 31.f) * std::max(0.55f, scaleY);
    float hw = (portalKind == 3) ? 13.5f : 16.5f;

    // Left & right sleek neon pillars (NO opaque solid fill covering middle!)
    for (int side = -1; side <= 1; side += 2) {
        float sx = side * hw;
        if (det >= DetailLevel::Medium)
            em.push(makeOrientedRect(tr, sx, 0.f, 5.0f, hh * 1.92f, 0.f, 3, 20, gCh, layer));
        em.push(makeOrientedRect(tr, sx, 0.f, 2.8f, hh * 1.90f, 0.f, 3, 22, 11, layer));
        em.push(makeOrientedRect(tr, sx, 0.f, 1.6f, hh * 1.86f, 0.f, 3, 25, ch, layer));
        em.push(makeOrientedRect(tr, sx + side * 0.4f, 0.f, 0.6f, hh * 1.78f, 0.f, 3, 26, 17, layer));
        // Subtle inward accent notches
        if (det >= DetailLevel::Full) {
            em.push(makeOrientedRect(tr, sx - side * 2.2f, 0.f, 2.6f, 2.6f, 45.f, 3, 26, ch, layer));
        }
    }

    // Top & bottom beveled arch emitters matching portal color
    for (int top = -1; top <= 1; top += 2) {
        float sy = top * hh;
        em.push(makeOrientedRect(tr, 0.f, sy, hw * 2.4f, 4.4f, 0.f, 3, 24, 11, layer));
        em.push(makeOrientedRect(tr, 0.f, sy, hw * 2.2f, 2.2f, 0.f, 3, 25, ch, layer));
        em.push(makeOrientedRect(tr, 0.f, sy + top * 1.8f, hw * 1.4f, 0.9f, 0.f, 3, 26, 17, layer));
        em.push(makeOrientedRect(tr, 0.f, sy + top * 5.2f, 4.6f, 4.6f, 45.f, 3, 26, ch, layer));
        em.push(makeOrientedRect(tr, 0.f, sy + top * 5.2f, 2.0f, 2.0f, 45.f, 3, 27, 17, layer));
    }

    // Speed chevrons inside portal
    if (portalKind == 3 && det >= DetailLevel::Medium) {
        for (int k = -1; k <= 1; ++k) {
            float cy = k * 14.f;
            emitWorldBeam(em, tr, -4.5f, cy + 4.5f, 3.8f, cy, 1.4f, 3, 27, ch, layer);
            emitWorldBeam(em, tr, -4.5f, cy - 4.5f, 3.8f, cy, 1.4f, 3, 27, ch, layer);
        }
    } else if (det == DetailLevel::Ultra) {
        int fg = ga.alloc();
        std::string fgrp = fmt::format("{}.{}", kDecoGroupTag, fg);
        for (int i = 0; i < 3; ++i)
            em.push(makeOrientedRect(tr, (i - 1) * 7.f, -hh * 0.45f + (i & 1) * 14.f, 2.2f, 2.2f, 45.f, 3, 24, ch, layer, 0.f, 0.f, fgrp.c_str()));
        em.push(makeMoveTrigger(std::max(0.f, tr.cx - 320.f), tr.cy + 40.f, fg, 0.f, hh * 0.8f, 5.5f, layer, 1));
    }
}

// Gargantua Black Hole (tuned low opacity so crisp & dark!)
static void appendBlackHole(DecoEmitter& em, float cx, float cy, float rad, GroupAllocator& ga, float trigX, int layer) {
    int mg = ga.alloc(); std::string grp = fmt::format("{}.{}", kDecoGroupTag, mg);
    const char* gp = grp.c_str();
    float trR = -8.f * kDegToRad, tc = std::cos(trR), ts = std::sin(trR);
    auto seg = [&](float rx, float ry, float tR, float dt, float thk, int zO, int ch, float mul = 1.15f) {
        float px = rx * std::cos(tR), py = ry * std::sin(tR);
        float dx = -rx * std::sin(tR), dy = ry * std::cos(tR);
        float wx = cx + px * tc + py * ts, wy = cy - px * ts + py * tc;
        float tx = dx * tc + dy * ts, ty = -dx * ts + dy * tc;
        em.push(makeWorldRect(wx, wy, std::hypot(tx, ty) * dt * mul, thk, std::atan2(-ty, tx) * kRadToDeg, -3, zO, ch, layer, gp));
    };
    auto disc = [&](float r, int slices, int zO, int ch) {
        float hs = kPi / (2.f * (float)slices), w = 2.f * r * std::cos(hs), h = 2.f * r * std::sin(hs) * 1.03f;
        for (int i = 0; i < slices && !em.full(); ++i) em.push(makeWorldRect(cx, cy, w, h, i * (180.f / (float)slices), -3, zO, ch, layer, gp));
    };
    disc(rad * 1.6f, 10, -50, 10);
    const int rSeg = 26; const float rDt = (2.f * kPi) / (float)rSeg;
    for (int i = 0; i < rSeg && !em.full(); ++i) {
        float t = i * rDt;
        seg(rad * 1.02f, rad * 1.15f, t, rDt, rad * 0.22f, -38, 6, 1.12f);
        seg(rad * 0.94f, rad * 1.06f, t, rDt, rad * 0.055f, -32, 3, 1.22f);
        seg(rad * 0.94f, rad * 1.06f, t, rDt, rad * 0.025f, -31, 17, 1.22f);
    }
    const int dSeg = 32; const float dDt = (2.f * kPi) / (float)dSeg;
    for (int i = 0; i < dSeg && !em.full(); ++i) {
        float t = (i + 0.5f) * dDt; bool front = (std::sin(t) < 0.f);
        float ds = front ? 1.12f : 0.92f;
        seg(rad * 2.55f, rad * 0.38f, t, dDt, rad * 0.30f * ds, front ? -18 : -46, 6, 1.12f);
        seg(rad * 2.15f, rad * 0.28f, t, dDt, rad * 0.10f * ds, front ? -14 : -42, 3, 1.22f);
        seg(rad * 1.98f, rad * 0.24f, t, dDt, rad * 0.045f * ds, front ? -12 : -40, 17, 1.22f);
    }
    disc(rad * 0.80f, 14, -24, 11);
    em.push(makeMoveTrigger(std::max(0.f, trigX), cy + 72.f, mg, 0.f, 18.f, 6.5f, layer, 1));
}

static void appendSwimmingFish(DecoEmitter& em, float cx, float cy, float size, bool right, int var, GroupAllocator& ga, float trigX, int layer) {
    float u = size / 36.f, d = right ? 1.f : -1.f;
    int sG = ga.alloc(), bG = ga.alloc();
    std::string grp = fmt::format("{}.{}", kDecoGroupTag, sG), bg = fmt::format("{}.{}", kDecoGroupTag, bG);
    auto pt = [&](float lx, float ly, float w, float h, float rot, int zO, int ch, const char* g) {
        em.push(makeWorldRect(cx + d * lx, cy + ly, w, h, d * rot, -3, zO, ch, layer, g));
    };
    pt(-21*u, 5.2f*u, 13*u, 5.5f*u, -28.f, -42, 8, grp.c_str());
    pt(-21*u, -5.2f*u, 13*u, 5.5f*u, 28.f, -42, 8, grp.c_str());
    pt(0.f, 0.f, 22*u, 15*u, 0.f, -40, 8, grp.c_str());
    pt(10.5f*u, 0.f, 10.6f*u, 10.6f*u, 45.f, -40, 8, grp.c_str());
    pt(-10.5f*u, 0.f, 10.6f*u, 10.6f*u, 45.f, -40, 8, grp.c_str());
    pt(0.f, 0.f, 3.6f*u, 15.f*u, 0.f, -39, 9, grp.c_str());
    pt(11*u, 2.2f*u, 3.4f*u, 3.4f*u, 45.f, -37, 9, grp.c_str());
    pt(11.6f*u, 2.2f*u, 1.8f*u, 1.8f*u, 45.f, -36, 11, grp.c_str());
    pt(20*u, 5.5f*u, 3.2f*u, 3.2f*u, 45.f, -38, 9, bg.c_str());
    em.push(makeMoveTrigger(std::max(0.f, trigX), cy + 28.f, sG, right ? 185.f : -140.f, var ? 14.f : -8.f, 11.5f, layer, 1));
    em.push(makeMoveTrigger(std::max(0.f, trigX), cy + 48.f, bG, right ? 18.f : -14.f, 54.f, 6.5f, layer, 1));
}

static void appendCustomBackground(DecoEmitter& em, const ColorPalette& pal, BgStyle req, float minX, float maxX, float minY, float maxY, int layer) {
    float x0 = minX - 580.f, x1 = maxX + 580.f, w = x1 - x0, cx = (x0 + x1) * 0.5f;
    float y0 = (minY < 0.f) ? (minY - 180.f) : 0.f, y1 = std::max(400.f, maxY + 360.f), h = y1 - y0;
    BgStyle st = req;
    if (st == BgStyle::Matched) {
        if (pal.hasBlackHole) st = BgStyle::VoidVortex;
        else if (pal.isAquatic) st = BgStyle::AquaticRays;
        else if (g_cfg.themeIdx == 6 || g_cfg.themeIdx == 16 || g_cfg.themeIdx == 21) st = BgStyle::CyberGrid;
        else if (pal.isHell) st = BgStyle::AccentFrame;
        else st = BgStyle::Starfield;
    }
    if (st == BgStyle::MinimalDark) { em.push(makeWorldRect(cx, y0 + h * 0.5f, w, h, 0.f, -3, -90, 1000, layer)); return; }
    const int bCh[5] = {1000, 12, 13, 14, 15};
    float bH = h / 5.f;
    for (int i = 0; i < 5; ++i) em.push(makeWorldRect(cx, y0 + (i + 0.5f) * bH, w, bH + 2.f, 0.f, -3, -90 + i, bCh[i], layer));

    int spans = std::clamp((int)std::ceil(w / 240.f), 4, 14);
    float sX = w / (float)spans;
    if (st == BgStyle::CyberGrid) {
        for (float gx = x0; gx <= x1 && !em.full(); gx += 90.f) em.push(makeWorldRect(gx, y0 + h * 0.5f, 1.3f, h, 0.f, -3, -74, 10, layer));
        for (float gy = y0; gy <= y1 && !em.full(); gy += 90.f) em.push(makeWorldRect(cx, gy, w, 1.3f, 0.f, -3, -74, 10, layer));
    } else if (st == BgStyle::VoidVortex) {
        for (int i = 0; i < spans && !em.full(); ++i) {
            float px = x0 + (i + 0.5f) * sX;
            if (i % 2 == 0) em.push(makeWorldRect(px + 20.f, y0 + h * 0.55f, 200.f, 18.f, -24.f, -3, -68, 10, layer));
            em.push(makeWorldRect(px + ((i * 53) % 100) - 50.f, y0 + h * 0.35f + ((i * 89) % 180), (i % 3 == 0) ? 4.2f : 2.4f, (i % 3 == 0) ? 4.2f : 2.4f, 45.f, -3, -64, (i % 3 == 0) ? 17 : 3, layer));
        }
    } else if (st == BgStyle::AquaticRays) {
        for (int i = 0; i < spans && !em.full(); ++i) {
            float px = x0 + (i + 0.5f) * sX;
            if (i % 2 == 0) em.push(makeWorldRect(px, y0 + h * 0.52f, 36.f, h * 1.3f, (i % 4 == 0) ? 14.f : 9.f, -3, -74, 10, layer));
            em.push(makeWorldRect(px - 18.f, y0 + 40.f, 10.f, 75.f, 6.f, -3, -72, 12, layer));
        }
    } else if (st == BgStyle::AccentFrame) {
        em.push(makeWorldRect(cx, y0 + 18.f, w, 2.0f, 0.f, -3, -68, 3, layer));
        for (int i = 0; i < spans && !em.full(); ++i) {
            float px = x0 + (i + 0.5f) * sX, ph = 90.f + ((i * 67) % 130);
            em.push(makeWorldRect(px, y0 + ph * 0.5f, 42.f, ph, 0.f, -3, -74, 12, layer));
            em.push(makeWorldRect(px, y0 + ph, 42.f, 2.0f, 0.f, -3, -70, 10, layer));
        }
    } else {
        for (int i = 0; i < spans * 2 && !em.full(); ++i) {
            float sx = x0 + ((i * 137) % std::max(100, (int)w));
            float sy = y0 + 28.f + ((i * 97) % std::max(100, (int)(h - 56.f)));
            float sz = (i % 4 == 0) ? 4.2f : 2.4f;
            em.push(makeWorldRect(sx, sy, sz, sz, 45.f, -3, -64, (i % 3 == 0) ? 17 : 3, layer));
        }
    }
}

// =========================================================
// MAIN BUILD ENGINE
// =========================================================

struct SolidInfo { GameObject* obj; float x, y, rot, sx, sy; };
struct CellKey { int x, y; bool operator==(const CellKey& o) const { return x == o.x && y == o.y; } };
struct CellKeyHash { size_t operator()(const CellKey& k) const { return ((size_t)k.x * 73856093u) ^ ((size_t)k.y * 19349663u); } };
struct DecoCounts { int blocks=0, slopes=0, spikes=0, saws=0, orbs=0, pads=0, portals=0, totalObjs=0; bool hitLimit=false; };

static std::string buildAutoDecoString(CCArray* sel, LevelEditorLayer* ed, DecoCounts& counts) {
    counts = {};
    ColorPalette pal = getActivePalette();
    int layer = g_cfg.layer;
    DecoEmitter em; em.limit = g_cfg.objectLimit; em.out.reserve(65536);

    int trigIdx = 0;
    auto pushCol = [&](int ch, ccColor3B col, bool blend, float op = 1.f) {
        setChannelColor(ed, ch, col, blend, op);
        em.push(makeColorTrigger(0.f, 380.f + (trigIdx++ * 16.f), ch, col, blend, op, layer), true);
    };
    if (ed) {
        // Theme palette channels (low-opacity blending fixes white blowout!)
        pushCol(1, pal.block, false, 1.f);
        pushCol(2, pal.inner, false, 1.f);
        pushCol(3, pal.trim, false, 1.f);
        pushCol(4, pal.accent, false, 1.f);
        pushCol(5, pal.shadow, false, 1.f);
        pushCol(6, blendColor(pal.trim, pal.accent, 0.25f), true, pal.isDark ? 0.14f : 0.10f);
        pushCol(7, pal.accent, true, pal.isDark ? 0.22f : 0.15f);
        pushCol(8, pal.alt1, false, 1.f);
        pushCol(9, pal.alt2, false, 1.f);
        pushCol(10, pal.trim, true, pal.isDark ? 0.11f : 0.08f);
        pushCol(11, {6, 5, 12}, false, 1.f);
        pushCol(17, blendColor(pal.accent, {255,255,255}, 0.45f), false, 1.f);

        // True GD Gameplay Object Colors (Orb / Pad / Portal)!
        pushCol(20, {255,218,48}, false, 1.f);   // Yellow / Gold
        pushCol(21, {255,86,198}, false, 1.f);   // Pink / Magenta
        pushCol(22, {255,62,68}, false, 1.f);    // Red / Crimson
        pushCol(23, {64,212,255}, false, 1.f);   // Cyan / Blue
        pushCol(24, {68,248,122}, false, 1.f);   // Green / Lime
        pushCol(25, {192,88,255}, false, 1.f);   // Purple / Violet
        pushCol(26, {255,158,48}, false, 1.f);   // Orange / Amber
        pushCol(27, {16,14,24}, false, 1.f);     // Black Orb Core
        pushCol(28, {224,236,255}, false, 1.f);  // Silver / Robot
        pushCol(30, {255,218,48}, true, 0.20f);  // Yellow Glow
        pushCol(31, {255,86,198}, true, 0.20f);  // Pink Glow
        pushCol(32, {255,62,68}, true, 0.20f);   // Red Glow
        pushCol(33, {64,212,255}, true, 0.20f);  // Cyan Glow
        pushCol(34, {68,248,122}, true, 0.20f);  // Green Glow
        pushCol(35, {192,88,255}, true, 0.20f);  // Purple Glow
        pushCol(36, {255,158,48}, true, 0.20f);  // Orange Glow

        if (g_cfg.bgEnabled) {
            pushCol(1000, pal.bg, false, 1.f);
            pushCol(12, blendColor(pal.bg, pal.bgTop, 0.25f), false, 1.f);
            pushCol(13, blendColor(pal.bg, pal.bgTop, 0.50f), false, 1.f);
            pushCol(14, blendColor(pal.bg, pal.bgTop, 0.75f), false, 1.f);
            pushCol(15, pal.bgTop, false, 1.f);
            pushCol(1001, pal.ground1, false, 1.f);
            pushCol(1002, pal.line, false, 1.f);
            pushCol(1009, pal.ground2, false, 1.f);
        }
    }

    std::vector<SolidInfo> solids;
    std::unordered_map<CellKey, std::vector<size_t>, CellKeyHash> grid;
    std::vector<GameObject*> slopes, spikes, saws, orbs, pads, portals;
    float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
    auto expB = [&](float x, float y) { minX=std::min(minX,x); maxX=std::max(maxX,x); minY=std::min(minY,y); maxY=std::max(maxY,y); };

    for (auto* obj : CCArrayExt<GameObject*>(sel)) {
        if (!obj || obj->m_objectID == 31) continue;
        CCPoint p = obj->getPosition();
        GameplayColor pc;
        if (getPortalInfo(obj->m_objectID, pc) != 0) {
            if (g_cfg.doPortals) { portals.push_back(obj); expB(p.x, p.y); }
        } else if (getPadColor(obj->m_objectID).solidCh != 0) {
            if (g_cfg.doPads) { pads.push_back(obj); expB(p.x, p.y); }
        } else if (getOrbColor(obj->m_objectID).solidCh != 0) {
            if (g_cfg.doOrbs) { orbs.push_back(obj); expB(p.x, p.y); }
        } else if (obj->m_objectType == GameObjectType::Solid) {
            if (g_cfg.doBlocks) {
                float sx = std::max(0.15f, std::abs(obj->getScaleX())), sy = std::max(0.15f, std::abs(obj->getScaleY()));
                grid[{(int)std::floor(p.x / 30.f), (int)std::floor(p.y / 30.f)}].push_back(solids.size());
                solids.push_back({obj, p.x, p.y, obj->getRotation(), sx, sy});
                expB(p.x, p.y);
            }
        } else if (obj->m_objectType == GameObjectType::Slope) {
            if (g_cfg.doSlopes) { slopes.push_back(obj); expB(p.x, p.y); }
        } else if (obj->m_objectType == GameObjectType::Hazard || obj->m_objectType == GameObjectType::AnimatedHazard) {
            if (isSawObject(obj)) { if (g_cfg.doSaws) { saws.push_back(obj); expB(p.x, p.y); } }
            else { if (g_cfg.doSpikes) { spikes.push_back(obj); expB(p.x, p.y); } }
        }
    }

    counts.blocks = (int)solids.size(); counts.slopes = (int)slopes.size();
    counts.spikes = (int)spikes.size(); counts.saws = (int)saws.size();
    counts.orbs = (int)orbs.size(); counts.pads = (int)pads.size(); counts.portals = (int)portals.size();

    if (solids.empty() && slopes.empty() && spikes.empty() && saws.empty() && orbs.empty() && pads.empty() && portals.empty())
        return "";

    GroupAllocator ga{findNextFreeGroupID(ed)};
    if (g_cfg.bgEnabled && !em.full()) appendCustomBackground(em, pal, g_cfg.bgStyle, minX, maxX, minY, maxY, layer);
    if (g_cfg.spawnFX && pal.hasBlackHole && !em.full()) {
        float bx = (minX + maxX) * 0.5f, by = std::max(175.f, (minY + maxY) * 0.5f + 72.f);
        appendBlackHole(em, bx, by, 68.f, ga, bx - 420.f, layer);
    }
    if (g_cfg.spawnFX && pal.isAquatic && !em.full()) {
        float spanW = maxX - minX;
        int cnt = std::clamp((int)std::ceil(spanW / 240.f) + 2, 3, 5);
        for (int i = 0; i < cnt && !em.full(); ++i) {
            float fx = minX + spanW * ((i + 0.5f) / (float)cnt);
            appendSwimmingFish(em, fx, std::max(95.f, minY + 45.f) + (i * 47) % 120, 26.f + (i * 9) % 14, i % 2 == 0, i % 2, ga, fx - 380.f, layer);
        }
    }

    auto hasNb = [&](const SolidInfo& cur, float lx, float ly) {
        float rad = cur.rot * kDegToRad, c = std::cos(rad), sn = std::sin(rad);
        float tx = cur.x + (lx * cur.sx) * c + (ly * cur.sy) * sn;
        float ty = cur.y - (lx * cur.sx) * sn + (ly * cur.sy) * c;
        float tol = 8.f * std::max(cur.sx, cur.sy);
        int cx = (int)std::floor(tx / 30.f), cy = (int)std::floor(ty / 30.f);
        int rc = std::clamp((int)std::ceil(std::max(cur.sx, cur.sy) * 1.1f), 1, 2);
        for (int dx = -rc; dx <= rc; ++dx)
            for (int dy = -rc; dy <= rc; ++dy) {
                auto it = grid.find({cx + dx, cy + dy});
                if (it == grid.end()) continue;
                for (size_t ni : it->second) {
                    const auto& o = solids[ni];
                    if (std::abs(o.x - cur.x) < 1.f && std::abs(o.y - cur.y) < 1.f) continue;
                    if (std::abs(o.sx - cur.sx) > 0.25f || std::abs(o.sy - cur.sy) > 0.25f) continue;
                    if (std::abs(o.x - tx) <= tol && std::abs(o.y - ty) <= tol) return true;
                }
            }
        return false;
    };

    for (const auto& b : solids) {
        if (em.full()) break;
        bool hT = hasNb(b, 0.f, 30.f), hB = hasNb(b, 0.f, -30.f), hL = hasNb(b, -30.f, 0.f), hR = hasNb(b, 30.f, 0.f);
        int gx = (int)std::round(b.x / (30.f * b.sx)), gy = (int)std::round(b.y / (30.f * b.sy));
        if (g_cfg.extrude3D)
            em.push(makeOrientedRect({b.x, b.y, b.rot, false, false}, 0.f, 0.f, 30.f * b.sx, 30.f * b.sy, 0.f, 1, 5, 5, layer, 4.5f, -4.5f));
        DrawTarget dt;
        dt.em = &em; dt.tr = {b.x, b.y, b.rot, false, false}; dt.sx = b.sx; dt.sy = b.sy; dt.layer = layer;
        drawThemeBlock(dt, g_cfg.themeIdx, gx, gy, hT, hB, hL, hR, g_cfg.detail, false);
        if (g_cfg.hideBlocks) hideOriginalObject(b.obj);
    }

    auto objSz = [](GameObject* o) -> CCSize {
        float sx = std::max(0.15f, std::abs(o->getScaleX())), sy = std::max(0.15f, std::abs(o->getScaleY()));
        CCSize s = o->getContentSize();
        return {(s.width >= 4.f) ? s.width * sx : 30.f * sx, (s.height >= 4.f) ? s.height * sy : 30.f * sy};
    };

    for (auto* o : slopes) {
        if (em.full()) break;
        CCSize s = objSz(o);
        appendSlopeDeco(em, {o->getPositionX(), o->getPositionY(), o->getRotation(), o->isFlipX(), o->isFlipY()}, s.width, s.height, g_cfg.detail, g_cfg.extrude3D, layer);
        if (g_cfg.hideSlopes) hideOriginalObject(o);
    }
    for (auto* o : spikes) {
        if (em.full()) break;
        CCSize s = objSz(o);
        appendSpikeDeco(em, {o->getPositionX(), o->getPositionY(), o->getRotation(), o->isFlipX(), o->isFlipY()}, s.width, s.height, g_cfg.detail, g_cfg.extrude3D, layer);
        if (g_cfg.hideHazards) hideOriginalObject(o);
    }
    int sawIdx = 0;
    for (auto* o : saws) {
        if (em.full()) break;
        CCSize s = objSz(o);
        appendSawDeco(em, {o->getPositionX(), o->getPositionY(), o->getRotation(), o->isFlipX(), o->isFlipY()}, std::max(s.width, s.height) * 0.5f, g_cfg.detail, ga, sawIdx++, layer);
        if (g_cfg.hideHazards) hideOriginalObject(o);
    }
    for (auto* o : orbs) {
        if (em.full()) break;
        appendOrbDeco(em, o->getPositionX(), o->getPositionY(), o->m_objectID, std::abs(o->getScaleX()), g_cfg.detail, ga, layer);
        if (g_cfg.hideOrbs) hideOriginalObject(o);
    }
    for (auto* o : pads) {
        if (em.full()) break;
        appendPadDeco(em, {o->getPositionX(), o->getPositionY(), o->getRotation(), o->isFlipX(), o->isFlipY()}, o->m_objectID, std::abs(o->getScaleX()), g_cfg.detail, layer);
        if (g_cfg.hidePads) hideOriginalObject(o);
    }
    for (auto* o : portals) {
        if (em.full()) break;
        GameplayColor pc;
        int pKind = getPortalInfo(o->m_objectID, pc);
        appendPortalDeco(em, {o->getPositionX(), o->getPositionY(), o->getRotation(), o->isFlipX(), o->isFlipY()}, o->m_objectID, pKind, std::abs(o->getScaleY()), g_cfg.detail, ga, layer);
        if (g_cfg.hidePortals) hideOriginalObject(o);
    }

    counts.totalObjs = em.count;
    counts.hitLimit = em.hitLimit;
    return em.out;
}

static int clearAllDeco(LevelEditorLayer* ed) {
    if (!ed || !ed->m_objects) return 0;
    std::vector<GameObject*> rm;
    for (auto* o : CCArrayExt<GameObject*>(ed->m_objects)) {
        if (!o) continue;
        auto gs = o->getSaveString(ed);
        if (!gs.empty() && hasGroupInSaveStr(gs.c_str(), kDecoGroupTag)) rm.push_back(o);
        else if (o->m_isHide) { o->m_isHide = false; o->setOpacity(255); o->setVisible(true); }
    }
    for (auto* o : rm) ed->removeObject(o, true);
    return (int)rm.size();
}

// =========================================================
// GRAFFITI "V" LOGO BUTTON
// =========================================================

static CCNode* makeGraffitiVButton() {
    float w = 36.f, h = 28.f;
    auto root = CCNode::create();
    root->ignoreAnchorPointForPosition(false);
    root->setContentSize({w, h});
    root->setAnchorPoint({0.5f, 0.5f});

    auto plate = makeRoundedBox(w, h, {14, 10, 24}, 248, {182, 86, 255}, 255, 1.5f);
    plate->setPosition({w * 0.5f, h * 0.5f});
    root->addChild(plate, 0);
    root->addChild(makeRotRectNode(w * 0.5f, h * 0.5f - 1.f, 22.f, 6.f, -12.f, {228, 62, 134}, 72), 2);
    drawNodeBeam(root, 8.5f, 22.5f, 17.5f, 5.5f, 6.6f, {0,0,0}, 3);
    drawNodeBeam(root, 27.5f, 23.0f, 17.5f, 5.5f, 6.2f, {0,0,0}, 3);
    drawNodeBeam(root, 8.5f, 22.5f, 17.5f, 5.5f, 4.2f, {178,86,255}, 4);
    drawNodeBeam(root, 27.5f, 23.0f, 17.5f, 5.5f, 3.8f, {244,78,152}, 4);
    drawNodeBeam(root, 7.6f, 23.0f, 16.6f, 6.4f, 1.3f, {242,228,255}, 5);
    drawNodeBeam(root, 28.0f, 23.2f, 18.8f, 6.4f, 1.1f, {255,224,240}, 5);
    drawNodeBeam(root, 5.5f, 21.5f, 10.5f, 23.5f, 2.2f, {204,132,255}, 5);
    root->addChild(makeRotRectNode(17.5f, 3.2f, 2.2f, 2.8f, 0.f, {244,78,152}, 255), 5);
    return root;
}

// =========================================================
// MAIN 30-THEME VISUAL GALLERY POPUP (LIKE preview_30.png!)
// =========================================================

class AutoDecoPopup : public geode::Popup {
protected:
    EditorUI* m_editorUI = nullptr;
    CCNode* m_uiLayer = nullptr;
    CCMenu* m_uiMenu = nullptr;

    bool init(EditorUI* editorUI) {
        if (!Popup::init(512.f, 304.f)) return false;
        m_editorUI = editorUI;
        if (m_bgSprite) m_bgSprite->setColor({12, 11, 20});
        this->setTitle("VOX AUTO DECO v9.0");
        if (m_title) { m_title->setScale(0.62f); m_title->setPositionY(286.f); }

        m_uiLayer = CCNode::create();
        m_uiLayer->setContentSize(m_mainLayer->getContentSize());
        m_mainLayer->addChild(m_uiLayer, 5);

        m_uiMenu = CCMenu::create();
        m_uiMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(m_uiMenu, 10);

        rebuildAll();
        return true;
    }

    CCMenuItemSpriteExtra* addPill(float cx, float cy, float w, float h, const char* txt, ccColor3B bg, ccColor3B border, ccColor3B textCol, float scale, SEL_MenuHandler cb, int tag = 0, bool bold = true) {
        auto box = makeRoundedBox(w, h, bg, 245, border, 245, 1.15f);
        auto lbl = makeText(txt, scale, textCol, bold);
        lbl->setPosition({w * 0.5f, h * 0.5f + 0.4f});
        box->addChild(lbl, 3);
        auto btn = CCMenuItemSpriteExtra::create(box, this, cb);
        btn->setTag(tag); btn->setPosition({cx, cy});
        m_uiMenu->addChild(btn);
        return btn;
    }

    // Renders a 5-block live preview card using the EXACT SAME drawThemeBlock() as the editor!
    CCNode* makeThemePreviewCard(int idx, const ColorPalette& cardPal, bool selected) {
        const float W = 92.f, H = 32.f;
        auto card = CCNode::create();
        card->ignoreAnchorPointForPosition(false);
        card->setContentSize({W, H});
        card->setAnchorPoint({0.5f, 0.5f});

        ccColor3B bd = selected ? ccColor3B{255,255,255} : cardPal.trim;
        auto frame = makeRoundedBox(W, H, cardPal.bg, 255, bd, selected ? 255 : 150, selected ? 1.8f : 0.9f);
        frame->setPosition({W * 0.5f, H * 0.5f});
        card->addChild(frame, 0);

        // Soft mini gradient top band
        card->addChild(makeRectNode(1.f, 11.f, W - 2.f, 13.f, cardPal.bgTop, 255), 1);

        // Header bar with number + theme name
        card->addChild(makeRectNode(1.f, 24.f, W - 2.f, 7.2f, {10,10,16}, 178), 80);
        auto nm = makeText(kThemes[idx].name, 0.30f, selected ? ccColor3B{255,255,255} : cardPal.accent, false);
        nm->setAnchorPoint({0.f, 0.5f});
        nm->setPosition({3.5f, 27.6f});
        card->addChild(nm, 85);

        // Exact 1:1 5-block strip rendered with drawThemeBlock!
        const float sc = 0.42f; // 5 blocks * 30 * 0.42 = 63px wide inside 92px card
        for (int b = 0; b < 5; ++b) {
            DrawTarget dt;
            dt.node = card;
            dt.pal = &cardPal;
            dt.cardScale = sc;
            dt.cardCX = W * 0.5f + (b - 2) * (30.f * sc);
            dt.cardCY = 11.2f;
            drawThemeBlock(dt, idx, b, 0, false, false, b > 0, b < 4, DetailLevel::Full, true);
        }

        // Tiny glowing highlight dot if selected
        if (selected) card->addChild(makeRotRectNode(W - 6.f, 27.6f, 4.f, 4.f, 45.f, cardPal.accent, 255), 90);
        return card;
    }

    void rebuildAll() {
        m_uiLayer->removeAllChildren();
        m_uiMenu->removeAllChildren();
        const auto& L = kLoc[(int)g_cfg.lang];
        ColorPalette pal = getActivePalette();

        m_uiLayer->addChild(makeRectNode(14.f, 271.f, 484.f, 1.4f, pal.trim, 230), 1);

        // Tab bar: THEMES 30 | COLOR | CONFIG | Lang
        auto tabBtn = [&](int id, float cx, float w, const char* lbl) {
            bool act = ((int)g_cfg.tab == id);
            addPill(cx, 256.f, w, 20.f, lbl,
                act ? blendColor({24,20,38}, pal.trim, 0.42f) : ccColor3B{24,20,34},
                act ? pal.accent : ccColor3B{64,56,88},
                act ? ccColor3B{255,252,255} : ccColor3B{168,162,188},
                0.24f, menu_selector(AutoDecoPopup::onSwitchTab), id);
        };
        tabBtn(0, 74.f, 120.f, L.tabThemes);
        tabBtn(1, 204.f, 120.f, L.tabColor);
        tabBtn(2, 334.f, 120.f, L.tabConfig);
        addPill(458.f, 256.f, 76.f, 20.f, kLangCodes[(int)g_cfg.lang], {34,26,52}, pal.accent, {245,240,255}, 0.24f, menu_selector(AutoDecoPopup::onCycleLang));

        if (g_cfg.tab == StudioTab::Themes) buildThemesTab();
        else if (g_cfg.tab == StudioTab::Color) buildColorTab(pal, L);
        else buildConfigTab(pal, L);

        // Bottom action bar
        addPill(58.f, 18.f, 88.f, 24.f, L.clear, {78,24,38}, {238,78,108}, {255,236,240}, 0.24f, menu_selector(AutoDecoPopup::onClearDeco));
        addPill(158.f, 18.f, 92.f, 24.f, g_cfg.bgEnabled ? L.bgOn : L.bgOff,
            g_cfg.bgEnabled ? ccColor3B{26,76,68} : ccColor3B{38,34,48},
            g_cfg.bgEnabled ? ccColor3B{86,232,196} : ccColor3B{88,80,108},
            {245,250,255}, 0.22f, menu_selector(AutoDecoPopup::onToggleBG));

        std::string badge = fmt::format("{} | {}", kThemes[g_cfg.themeIdx].name, (g_cfg.objectLimit <= 0) ? L.unlimited : fmt::format("{}", g_cfg.objectLimit).c_str());
        auto bLbl = makeText(badge.c_str(), 0.34f, pal.accent, false);
        bLbl->setPosition({270.f, 18.f});
        m_uiLayer->addChild(bLbl, 4);

        addPill(424.f, 18.f, 148.f, 24.f, L.decorate, blendColor(pal.trim, {24,18,38}, 0.22f), pal.accent, {255,252,255}, 0.27f, menu_selector(AutoDecoPopup::onApplyDeco));
    }

    void buildThemesTab() {
        // Exact 5x6 visual grid like preview_30.png!
        for (int i = 0; i < kThemeCount; ++i) {
            int col = i % 5, row = i / 5;
            float cx = 60.f + col * 98.f;
            float cy = 226.f - row * 35.f;
            ColorPalette cp = getThemePalette(i);
            bool sel = (g_cfg.themeIdx == i);
            auto card = makeThemePreviewCard(i, cp, sel);
            auto btn = CCMenuItemSpriteExtra::create(card, this, menu_selector(AutoDecoPopup::onPickTheme));
            btn->setTag(i);
            btn->setPosition({cx, cy});
            m_uiMenu->addChild(btn);
        }
    }

    void buildColorTab(const ColorPalette& pal, const LocStrings& L) {
        auto box = makeRoundedBox(484.f, 206.f, {18,16,28}, 240, {56,48,80}, 220, 1.2f);
        box->setPosition({256.f, 138.f});
        m_uiLayer->addChild(box, 0);

        auto hint = makeText(L.colorHint, 0.36f, {212,206,232}, false);
        hint->setAnchorPoint({0.f, 0.5f});
        hint->setPosition({26.f, 224.f});
        m_uiLayer->addChild(hint, 2);

        // 16 Override swatches (4x4)
        for (int i = 0; i < 16; ++i) {
            const auto& ov = kColorOverrides[i];
            bool act = (!g_cfg.useCustomRGB && g_cfg.useColorOverride && g_cfg.colorOverrideIdx == i);
            float cx = 82.f + (i % 4) * 116.f;
            float cy = 192.f - (i / 4) * 28.f;
            auto card = makeRoundedBox(106.f, 23.f, {26,22,38}, 250, act ? pal.accent : ov.trim, act ? 255 : 170, 1.1f);
            card->addChild(makeRectNode(4.f, 4.f, 14.f, 15.f, ov.bg), 2);
            card->addChild(makeRectNode(18.f, 4.f, 14.f, 15.f, ov.block), 2);
            card->addChild(makeRectNode(32.f, 4.f, 14.f, 15.f, ov.trim), 2);
            auto nm = makeText(ov.name, 0.33f, {240,236,250}, false);
            nm->setAnchorPoint({0.f, 0.5f});
            nm->setPosition({50.f, 11.5f});
            card->addChild(nm, 3);
            auto btn = CCMenuItemSpriteExtra::create(card, this, menu_selector(AutoDecoPopup::onPickOverride));
            btn->setTag(i); btn->setPosition({cx, cy});
            m_uiMenu->addChild(btn);
        }

        // Custom RGB bar + live 3-block theme swatch
        ccColor3B c = g_cfg.useCustomRGB ? g_cfg.customRGB : pal.trim;
        m_uiLayer->addChild(makeRectNode(28.f, 52.f, 34.f, 34.f, c, 255), 2);
        auto addRGB = [&](int ch, float x, const char* nm, int val) {
            auto lb = makeText(fmt::format("{}:{}", nm, val).c_str(), 0.38f, {235,232,248}, false);
            lb->setPosition({x, 80.f});
            m_uiLayer->addChild(lb, 2);
            addPill(x - 18.f, 60.f, 28.f, 18.f, "-", {36,30,50}, {90,82,118}, {245,245,255}, 0.25f, menu_selector(AutoDecoPopup::onStepRGB), ch * 2);
            addPill(x + 18.f, 60.f, 28.f, 18.f, "+", {52,36,84}, pal.accent, {245,245,255}, 0.25f, menu_selector(AutoDecoPopup::onStepRGB), ch * 2 + 1);
        };
        addRGB(0, 116.f, "R", c.r);
        addRGB(1, 206.f, "G", c.g);
        addRGB(2, 296.f, "B", c.b);
        addPill(424.f, 68.f, 108.f, 26.f, L.reset, {68,28,38}, {218,78,108}, {255,236,240}, 0.22f, menu_selector(AutoDecoPopup::onResetColor));
    }

    void buildConfigTab(const ColorPalette& pal, const LocStrings& L) {
        auto box = makeRoundedBox(484.f, 206.f, {18,16,28}, 240, {56,48,80}, 220, 1.2f);
        box->setPosition({256.f, 138.f});
        m_uiLayer->addChild(box, 0);

        auto row = [&](float y, const char* key, const char* val, SEL_MenuHandler cb) {
            auto k = makeText(key, 0.38f, {220,214,240}, false);
            k->setAnchorPoint({0.f, 0.5f}); k->setPosition({30.f, y});
            m_uiLayer->addChild(k, 2);
            addPill(218.f, y, 136.f, 21.f, val, {40,32,62}, pal.trim, {248,244,255}, 0.22f, cb);
        };

        std::string limVal = (g_cfg.objectLimit <= 0) ? std::string(L.unlimited) : fmt::format("{}", g_cfg.objectLimit);
        auto limK = makeText(L.objLimit, 0.38f, {220,214,240}, false);
        limK->setAnchorPoint({0.f, 0.5f}); limK->setPosition({30.f, 218.f});
        m_uiLayer->addChild(limK, 2);
        addPill(152.f, 218.f, 26.f, 21.f, "-", {36,30,50}, {88,80,114}, {245,245,255}, 0.26f, menu_selector(AutoDecoPopup::onStepLimit), -1);
        addPill(218.f, 218.f, 94.f, 21.f, limVal.c_str(), {42,32,66}, pal.accent, {255,250,255}, 0.21f, menu_selector(AutoDecoPopup::onCycleLimitPreset));
        addPill(284.f, 218.f, 26.f, 21.f, "+", {52,36,84}, pal.accent, {245,245,255}, 0.26f, menu_selector(AutoDecoPopup::onStepLimit), 1);

        row(190.f, L.detail, kDetailNames[(int)g_cfg.detail], menu_selector(AutoDecoPopup::onCycleDetail));
        row(162.f, L.bgStyle, kBgNames[(int)g_cfg.bgStyle], menu_selector(AutoDecoPopup::onCycleBg));
        row(134.f, L.layer, fmt::format("L{}", g_cfg.layer).c_str(), menu_selector(AutoDecoPopup::onCycleLayer));

        // Right side mini 5-block live preview of active theme + color override!
        ColorPalette activePal = getActivePalette();
        auto pv = makeThemePreviewCard(g_cfg.themeIdx, activePal, true);
        pv->setScale(1.48f);
        pv->setPosition({402.f, 178.f});
        m_uiLayer->addChild(pv, 3);

        // Deco Targets Row (BLK, SLP, SPK, SAW, ORB, PAD, PRT, 3D, FX)
        struct QT { const char* lbl; bool on; int id; };
        const QT qts[9] = {
            {"BLK", g_cfg.doBlocks, 0}, {"SLP", g_cfg.doSlopes, 1}, {"SPK", g_cfg.doSpikes, 2},
            {"SAW", g_cfg.doSaws, 3},   {"ORB", g_cfg.doOrbs, 4},   {"PAD", g_cfg.doPads, 5},
            {"PRT", g_cfg.doPortals, 6},{"3D",  g_cfg.extrude3D, 7},{"FX",  g_cfg.spawnFX, 8}
        };
        for (int i = 0; i < 9; ++i) {
            addPill(48.f + i * 52.f, 94.f, 47.f, 22.f, qts[i].lbl,
                qts[i].on ? ccColor3B{54,36,88} : ccColor3B{30,26,40},
                qts[i].on ? pal.accent : ccColor3B{68,62,86},
                qts[i].on ? ccColor3B{248,242,255} : ccColor3B{138,132,156},
                0.20f, menu_selector(AutoDecoPopup::onQuickToggle), qts[i].id);
        }

        // Hide Original Row
        const QT hts[6] = {
            {"H.BLK", g_cfg.hideBlocks, 0}, {"H.SLP", g_cfg.hideSlopes, 1}, {"H.HAZ", g_cfg.hideHazards, 2},
            {"H.ORB", g_cfg.hideOrbs, 3},   {"H.PAD", g_cfg.hidePads, 4},   {"H.PRT", g_cfg.hidePortals, 5}
        };
        for (int i = 0; i < 6; ++i) {
            addPill(68.f + i * 75.f, 62.f, 68.f, 22.f, hts[i].lbl,
                hts[i].on ? ccColor3B{36,68,96} : ccColor3B{32,28,44},
                hts[i].on ? ccColor3B{118,212,255} : ccColor3B{68,62,88},
                {245,248,255}, 0.20f, menu_selector(AutoDecoPopup::onHideToggle), hts[i].id);
        }
    }

    void onSwitchTab(CCObject* s) { g_cfg.tab = (StudioTab)std::clamp(s->getTag(), 0, 2); rebuildAll(); }
    void onPickTheme(CCObject* s) { g_cfg.themeIdx = std::clamp(s->getTag(), 0, kThemeCount - 1); g_cfg.useColorOverride = false; g_cfg.useCustomRGB = false; rebuildAll(); }
    void onPickOverride(CCObject* s) { g_cfg.colorOverrideIdx = std::clamp(s->getTag(), 0, 15); g_cfg.useColorOverride = true; g_cfg.useCustomRGB = false; rebuildAll(); }
    void onResetColor(CCObject*) { g_cfg.useColorOverride = false; g_cfg.useCustomRGB = false; rebuildAll(); }
    void onCycleLang(CCObject*) { g_cfg.lang = (Lang)(((int)g_cfg.lang + 1) % 4); rebuildAll(); }
    void onCycleDetail(CCObject*) { g_cfg.detail = (DetailLevel)(((int)g_cfg.detail + 1) % 4); rebuildAll(); }
    void onCycleBg(CCObject*) { g_cfg.bgStyle = (BgStyle)(((int)g_cfg.bgStyle + 1) % 7); rebuildAll(); }
    void onCycleLayer(CCObject*) { g_cfg.layer = (g_cfg.layer >= 10) ? 1 : (g_cfg.layer + 1); rebuildAll(); }
    void onToggleBG(CCObject*) { g_cfg.bgEnabled = !g_cfg.bgEnabled; rebuildAll(); }
    void onStepLimit(CCObject* s) { g_cfg.objectLimit = std::clamp(g_cfg.objectLimit + s->getTag() * 1000, 0, 40000); rebuildAll(); }
    void onCycleLimitPreset(CCObject*) {
        const int p[6] = {2000, 5000, 12000, 20000, 40000, 0};
        int nxt = 0; for (int i = 0; i < 6; ++i) if (g_cfg.objectLimit == p[i]) { nxt = (i + 1) % 6; break; }
        g_cfg.objectLimit = p[nxt]; rebuildAll();
    }
    void onStepRGB(CCObject* s) {
        if (!g_cfg.useCustomRGB) g_cfg.customRGB = getActivePalette().trim;
        g_cfg.useCustomRGB = true;
        int ch = s->getTag() / 2, d = (s->getTag() % 2 == 0) ? -24 : 24;
        auto adj = [&](GLubyte& v) { v = (GLubyte)std::clamp((int)v + d, 0, 255); };
        if (ch == 0) adj(g_cfg.customRGB.r); else if (ch == 1) adj(g_cfg.customRGB.g); else adj(g_cfg.customRGB.b);
        rebuildAll();
    }
    void onQuickToggle(CCObject* s) {
        switch (s->getTag()) {
            case 0: g_cfg.doBlocks = !g_cfg.doBlocks; break;
            case 1: g_cfg.doSlopes = !g_cfg.doSlopes; break;
            case 2: g_cfg.doSpikes = !g_cfg.doSpikes; break;
            case 3: g_cfg.doSaws = !g_cfg.doSaws; break;
            case 4: g_cfg.doOrbs = !g_cfg.doOrbs; break;
            case 5: g_cfg.doPads = !g_cfg.doPads; break;
            case 6: g_cfg.doPortals = !g_cfg.doPortals; break;
            case 7: g_cfg.extrude3D = !g_cfg.extrude3D; break;
            case 8: g_cfg.spawnFX = !g_cfg.spawnFX; break;
        }
        rebuildAll();
    }
    void onHideToggle(CCObject* s) {
        switch (s->getTag()) {
            case 0: g_cfg.hideBlocks = !g_cfg.hideBlocks; break;
            case 1: g_cfg.hideSlopes = !g_cfg.hideSlopes; break;
            case 2: g_cfg.hideHazards = !g_cfg.hideHazards; break;
            case 3: g_cfg.hideOrbs = !g_cfg.hideOrbs; break;
            case 4: g_cfg.hidePads = !g_cfg.hidePads; break;
            case 5: g_cfg.hidePortals = !g_cfg.hidePortals; break;
        }
        rebuildAll();
    }
    void onClearDeco(CCObject*) {
        if (!m_editorUI || !m_editorUI->m_editorLayer) return;
        int n = clearAllDeco(m_editorUI->m_editorLayer);
        Notification::create(fmt::format("{}: {}", kLoc[(int)g_cfg.lang].cleared, n), n > 0 ? NotificationIcon::Success : NotificationIcon::Info)->show();
    }
    void onApplyDeco(CCObject*) {
        if (!m_editorUI || !m_editorUI->m_editorLayer) return;
        const auto& L = kLoc[(int)g_cfg.lang];
        auto sel = m_editorUI->getSelectedObjects();
        if (!sel || sel->count() == 0) { FLAlertLayer::create("Vox Auto Deco", L.needSel, "OK")->show(); return; }
        DecoCounts c;
        std::string str = buildAutoDecoString(sel, m_editorUI->m_editorLayer, c);
        if (str.empty()) { FLAlertLayer::create("Vox Auto Deco", L.noMatch, "OK")->show(); return; }
        m_editorUI->deselectAll();
        m_editorUI->pasteObjects(str, false, false);
        std::string msg = fmt::format("{} obj ({}b {}s {}sp {}sw {}o {}pd {}p)", c.totalObjs, c.blocks, c.slopes, c.spikes, c.saws, c.orbs, c.pads, c.portals);
        if (c.hitLimit) msg += std::string(" | ") + L.limitHit;
        Notification::create(msg, c.hitLimit ? NotificationIcon::Warning : NotificationIcon::Success)->show();
        this->onClose(nullptr);
    }

public:
    static AutoDecoPopup* create(EditorUI* editorUI) {
        auto ret = new AutoDecoPopup();
        if (ret && ret->init(editorUI)) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret); return nullptr;
    }
};

class $modify(VoxEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        if (auto menu = this->getChildByID("editor-buttons-menu")) {
            auto btn = CCMenuItemSpriteExtra::create(makeGraffitiVButton(), this, menu_selector(VoxEditorUI::onOpenAutoDeco));
            btn->setID("vox-auto-deco-btn"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onOpenAutoDeco(CCObject*) { AutoDecoPopup::create(this)->show(); }
};
