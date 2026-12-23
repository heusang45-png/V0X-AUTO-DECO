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

enum class Lang : int { ID = 0, EN = 1, ES = 2, RU = 3 };
enum class StudioTab : int { Deco = 0, Color = 1, Settings = 2 };
enum class DetailLevel : int { Minimal = 0, Medium = 1, Full = 2, Ultra = 3 };

enum class DecoPattern : int {
    Auto = 0, Frame = 1, Bevel = 2, Flat = 3,
    TopBar = 4, Shutter = 5, TPanel = 6, Pin = 7,
    Hatch = 8, FuelRod = 9, Anathema = 10, Cosmic = 11,
    NeonGrid = 12, Crystal = 13, FishScale = 14, BlackHole = 15
};

enum class BgStyle : int {
    Matched = 0, AccentFrame = 1, CyberGrid = 2, VoidVortex = 3,
    Starfield = 4, AquaticRays = 5, MinimalDark = 6
};

struct LocStrings {
    const char* tabDeco;
    const char* tabColor;
    const char* tabSet;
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
    const char* customCol;
    const char* reset;
    const char* toggles;
    const char* hideOri;
    const char* needSel;
    const char* noMatch;
    const char* limitHit;
    const char* cleared;
    const char* previewEmpty;
};

static const std::array<LocStrings, 4> kLoc = {{
    // ID
    {"DECO", "WARNA", "SETING", "HAPUS", "DEKORASI!", "BG: ON", "BG: OFF",
     "Limit Objek", "Tanpa Batas", "Detail", "Gaya BG", "Layer", "Bahasa",
     "Warna Kustom", "Reset", "Target Deco", "Sembunyi Ori",
     "Seleksi blok/spike/saw/orb/portal dulu!", "Tidak ada objek sesuai toggle.",
     "Batas objek tercapai", "Objek deco dihapus", "Sample Preview"},
    // EN
    {"DECO", "COLOR", "CONFIG", "CLEAR", "DECORATE!", "BG: ON", "BG: OFF",
     "Object Limit", "Unlimited", "Detail", "BG Style", "Layer", "Language",
     "Custom RGB", "Reset", "Deco Targets", "Hide Original",
     "Select blocks, spikes, saws, orbs, or portals first!", "No objects match enabled toggles.",
     "Object limit reached", "Cleared deco objects", "Sample Preview"},
    // ES
    {"DECO", "COLOR", "AJUSTES", "BORRAR", "DECORAR!", "FONDO: SI", "FONDO: NO",
     "Límite Obj.", "Sin límite", "Detalle", "Estilo Fondo", "Capa", "Idioma",
     "Color RGB", "Reiniciar", "Objetivos", "Ocultar Orig.",
     "¡Selecciona bloques, púas, sierras, orbes o portales!", "Ningún objeto coincide.",
     "Límite alcanzado", "Deco eliminada", "Vista Previa"},
    // RU
    {"ДЕКОР", "ЦВЕТ", "ОПЦИИ", "СБРОС", "СОЗДАТЬ!", "ФОН: ВКЛ", "ФОН: ВЫКЛ",
     "Лимит объ.", "Без лимита", "Детали", "Стиль фона", "Слой", "Язык",
     "Свой RGB", "Сбросить", "Цели декора", "Скрыть ориг.",
     "Сначала выдели блоки, шипы, пилы, орбы или порталы!", "Нет подходящих объектов.",
     "Достигнут лимит", "Декор удалён", "Предпросмотр"}
}};

static const std::array<const char*, 4> kLangCodes = {{"ID", "EN", "ES", "RU"}};
static const std::array<const char*, 4> kDetailNames = {{"Min", "Med", "Full", "Ultra"}};
static const std::array<const char*, 7> kBgNames = {{
    "Auto Match", "Frame", "CyberGrid", "VoidVortex", "Starfield", "AquaRays", "Minimal"
}};
static const std::array<const char*, 16> kPatternNames = {{
    "Auto", "Frame", "Bevel", "Flat",
    "TopBar", "Shutter", "TPanel", "Pin",
    "Hatch", "FuelRod", "Anathema", "Cosmic",
    "NeonGrid", "Crystal", "FishScale", "BlackHole"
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

static const std::array<ColorPalette, 32> kPalettes = {{
    {"Void",      true,  false, true,  false, {14,6,28},    {5,2,12},    {10,4,20},   {4,2,10},    {168,86,255}, {16,8,30},    {9,4,18},    {162,82,248}, {232,196,255},{3,1,8},     {214,118,255},{244,232,255}},
    {"B.Hole",    true,  false, true,  false, {6,4,16},     {2,2,8},     {4,3,12},    {2,1,6},     {102,152,255},{6,6,14},     {3,3,8},     {82,148,255}, {214,240,255},{1,1,4},     {126,212,255},{245,250,255}},
    {"Celest",    true,  false, true,  false, {10,14,38},   {4,6,20},    {8,10,28},   {4,5,14},    {118,186,255},{14,22,52},   {8,14,34},   {104,178,255},{222,246,255},{3,6,16},    {148,228,255},{244,252,255}},
    {"Cosmic",    true,  false, true,  false, {8,12,30},    {22,34,76},  {12,18,40},  {6,9,22},    {64,116,232}, {24,38,82},   {14,24,54},  {82,142,252}, {136,242,255},{7,10,26},   {96,226,255}, {234,250,255}},
    {"Anathma",   true,  false, false, true,  {16,5,9},     {6,2,4},     {12,4,7},    {5,2,3},     {198,28,62},  {24,8,14},    {14,4,8},    {194,32,64},  {255,122,148},{5,1,3},     {242,68,98},  {255,226,232}},
    {"Hell",      true,  false, false, true,  {32,6,8},     {12,3,4},    {18,4,6},    {8,2,3},     {238,52,42},  {26,5,7},     {16,3,5},    {232,46,42},  {255,152,96}, {6,1,2},     {255,198,64}, {255,224,198}},
    {"Inferno",   true,  false, false, true,  {40,10,4},    {14,4,2},    {20,5,2},    {9,2,1},     {255,92,26},  {30,9,4},     {18,5,2},    {255,86,24},  {255,206,118},{7,2,1},     {255,182,48}, {255,236,198}},
    {"RoseNoir",  true,  false, false, false, {24,8,16},    {10,3,8},    {18,6,14},   {8,3,6},     {228,74,126}, {38,14,26},   {24,8,16},   {226,78,128}, {255,176,204},{8,3,6},     {255,112,162},{255,236,244}},
    {"Reactor",   true,  false, false, false, {6,22,6},     {2,10,2},    {4,14,4},    {2,7,2},     {108,238,52}, {12,44,10},   {7,28,6},    {114,242,48}, {214,255,168},{3,12,3},    {168,255,72}, {234,255,204}},
    {"Circuit",   true,  false, false, false, {6,26,18},    {2,12,8},    {4,18,12},   {2,8,6},     {56,224,138}, {8,34,22},    {4,22,14},   {52,218,132}, {182,255,214},{2,10,6},    {248,198,68}, {228,255,240}},
    {"Cyber",     true,  false, false, false, {10,18,44},   {5,9,24},    {9,14,34},   {4,7,18},    {64,178,255}, {16,34,68},   {10,22,48},  {72,184,255}, {204,242,255},{4,8,20},    {255,182,92}, {230,245,255}},
    {"Tech",      true,  false, false, false, {10,22,34},   {6,12,22},   {10,18,30},  {5,9,16},    {58,206,232}, {12,28,44},   {8,18,30},   {56,206,238}, {184,248,255},{4,8,14},    {255,196,86}, {214,250,255}},
    {"Neon",      true,  false, false, false, {22,6,34},    {8,2,16},    {12,4,22},   {5,2,10},    {255,58,192}, {16,6,28},    {10,3,18},   {255,52,188}, {255,202,244},{4,1,8},     {48,248,255}, {238,255,255}},
    {"Synth",     true,  false, false, false, {38,10,48},   {12,4,24},   {18,6,34},   {8,2,16},    {255,86,178}, {24,10,46},   {14,6,30},   {255,92,178}, {255,212,148},{6,2,14},    {58,238,255}, {255,238,250}},
    {"Pulse",     true,  false, false, false, {16,10,44},   {6,4,20},    {10,6,30},   {5,3,14},    {118,108,255},{18,14,48},   {11,8,32},   {114,106,255},{212,214,255},{4,3,12},    {64,232,255}, {238,246,255}},
    {"Voltage",   true,  false, false, false, {12,14,36},   {4,6,18},    {8,10,26},   {4,5,14},    {255,224,58}, {16,20,48},   {10,12,32},  {255,218,52}, {255,252,188},{4,5,14},    {64,198,255}, {245,252,255}},
    {"Koi",       true,  true,  false, false, {16,62,74},   {6,28,38},   {10,36,44},  {5,20,26},   {248,136,72}, {18,48,60},   {10,30,40},  {246,124,62}, {252,244,226},{5,14,20},   {248,96,44},  {252,246,236}},
    {"Abyssal",   true,  true,  false, false, {8,38,66},    {3,12,26},   {6,18,36},   {2,8,18},    {46,218,228}, {10,32,54},   {6,20,38},   {44,212,226}, {168,255,248},{3,10,20},   {68,248,232}, {214,255,252}},
    {"Clown",     false, true,  false, false, {46,148,196}, {16,74,118}, {18,64,104}, {10,40,72},  {255,156,76}, {228,102,34}, {178,70,18}, {255,158,72}, {252,250,244},{112,40,12}, {255,118,32}, {255,252,246}},
    {"Betta",     true,  true,  false, false, {22,14,52},   {8,6,24},    {14,10,32},  {7,5,18},    {178,84,212}, {62,24,102},  {38,14,68},  {176,72,204}, {126,238,255},{18,8,34},   {218,74,212}, {118,242,255}},
    {"Gilded",    true,  false, false, false, {26,20,10},   {10,8,4},    {16,12,6},   {8,6,3},     {234,184,68}, {28,22,14},   {18,14,8},   {238,186,68}, {255,240,182},{6,4,2},     {255,212,92}, {255,250,224}},
    {"Solar",     true,  false, false, false, {42,22,6},    {16,8,2},    {22,11,3},   {10,5,2},    {255,168,38}, {36,16,6},    {22,10,4},   {255,164,34}, {255,242,178},{8,3,1},     {255,214,72}, {255,250,216}},
    {"Thorn",     true,  false, false, true,  {18,10,20},   {7,4,10},    {11,6,14},   {5,2,7},     {214,62,112}, {18,22,20},   {10,14,12},  {204,58,106}, {255,172,198},{4,6,5},     {82,214,122}, {244,232,238}},
    {"Moonlit",   true,  false, false, false, {18,24,46},   {8,12,24},   {12,16,30},  {6,8,16},    {168,192,238},{20,26,46},   {13,18,32},  {152,182,232},{234,242,255},{6,8,16},    {202,222,255},{245,248,255}},
    {"Fortress",  true,  false, false, false, {26,22,26},   {12,10,14},  {18,16,20},  {8,7,10},    {168,156,174},{34,30,38},   {22,19,26},  {162,150,172},{236,230,244},{8,7,10},    {238,134,62}, {245,238,232}},
    {"Stone",     true,  false, false, false, {36,40,48},   {18,20,26},  {24,27,34},  {12,14,18},  {162,174,192},{38,42,52},   {26,30,38},  {154,166,184},{228,234,244},{10,12,16},  {192,202,216},{242,246,250}},
    {"Modern",    false, false, false, false, {42,78,128},  {22,42,78},  {18,34,62},  {10,20,40},  {122,206,255},{24,52,92},   {18,38,70},  {110,198,255},{220,246,255},{8,16,32},   {255,162,108},{240,248,255}},
    {"Frost",     false, false, false, false, {62,138,178}, {22,68,104}, {16,48,78},  {8,26,46},   {148,238,255},{26,78,116},  {18,58,92},  {132,228,255},{236,252,255},{10,32,54},  {178,244,255},{248,254,255}},
    {"Sakura",    false, false, false, false, {128,74,116}, {64,34,62},  {48,24,46},  {28,14,28},  {246,142,184},{78,38,68},   {52,24,46},  {242,136,178},{255,222,238},{26,12,24},  {255,138,184},{255,244,248}},
    {"Candy",     false, false, false, false, {182,82,138}, {96,38,86},  {64,26,62},  {38,14,38},  {255,168,216},{118,46,98},  {88,32,74},  {255,142,204},{255,234,248},{42,14,38},  {132,246,224},{255,248,252}},
    {"Whiteout",  false, false, false, false, {178,188,206},{122,132,152},{92,102,122},{66,74,92},  {255,255,255},{204,212,226},{172,182,198},{255,255,255},{255,255,255},{108,116,136},{108,122,148},{255,255,255}},
    {"Toxic",     true,  false, false, false, {18,28,8},    {8,14,4},    {12,20,6},   {6,10,3},    {198,255,48}, {22,36,10},   {14,24,6},   {182,255,42}, {238,255,182},{4,8,2},     {255,226,48}, {245,255,216}}
}};

struct StudioConfig {
    Lang lang = Lang::ID;
    StudioTab tab = StudioTab::Deco;
    int paletteIdx = 0; // Void
    DecoPattern pattern = DecoPattern::Auto;
    DetailLevel detail = DetailLevel::Full;
    BgStyle bgStyle = BgStyle::Matched;
    int layer = 6;
    int objectLimit = 4000; // 0 = unlimited
    bool bgEnabled = true;
    bool doBlocks = true;
    bool doSlopes = true;
    bool doSpikes = true;
    bool doSaws = true;
    bool doOrbs = true;
    bool doPortals = true;
    bool extrude3D = true;
    bool spawnFX = true;
    bool hideBlocks = true;
    bool hideSlopes = true;
    bool hideHazards = true;
    bool hideOrbs = false;
    bool hidePortals = false;
    bool hasCustomColor = false;
    ccColor3B customColor = {178, 72, 255};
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

static ColorPalette getActivePalette() {
    ColorPalette p = kPalettes[std::clamp(g_cfg.paletteIdx, 0, static_cast<int>(kPalettes.size()) - 1)];
    if (g_cfg.hasCustomColor) {
        ccColor3B c = g_cfg.customColor;
        p.bgTop = blendColor({0,0,0}, c, 0.24f);
        p.bg = blendColor({0,0,0}, c, 0.10f);
        p.ground1 = blendColor({0,0,0}, c, 0.14f);
        p.ground2 = blendColor({0,0,0}, c, 0.06f);
        p.line = blendColor(c, {255,255,255}, 0.35f);
        p.block = blendColor({0,0,0}, c, 0.28f);
        p.inner = blendColor({0,0,0}, c, 0.17f);
        p.trim = blendColor(c, {255,255,255}, 0.22f);
        p.accent = blendColor(c, {255,255,255}, 0.72f);
        p.shadow = blendColor({0,0,0}, c, 0.08f);
        p.alt1 = blendColor(c, {255,255,255}, 0.44f);
        p.alt2 = blendColor(c, {255,255,255}, 0.86f);
    }
    return p;
}

static bool isAsciiStr(const char* s) {
    if (!s) return true;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(s); *p; ++p) {
        if (*p >= 0x80) return false;
    }
    return true;
}

static CCNode* makeText(const char* s, float scale, ccColor3B col, bool bold = false) {
    if (isAsciiStr(s)) {
        auto lbl = CCLabelBMFont::create(s, bold ? "bigFont.fnt" : "chatFont.fnt");
        lbl->setScale(scale);
        lbl->setColor(col);
        return lbl;
    }
    float px = bold ? (scale * 34.f) : (scale * 20.f);
    auto lbl = CCLabelTTF::create(s, "", std::max(7.f, px));
    lbl->setColor(col);
    return lbl;
}

static CCLayerColor* makeRectNode(float x, float y, float w, float h, ccColor3B col, GLubyte op = 255) {
    auto n = CCLayerColor::create({col.r, col.g, col.b, op}, w, h);
    n->setPosition({x, y});
    return n;
}

static CCLayerColor* makeRotRectNode(float cx, float cy, float w, float h, float rotDeg, ccColor3B col, GLubyte op = 255) {
    auto n = CCLayerColor::create({col.r, col.g, col.b, op}, w, h);
    n->ignoreAnchorPointForPosition(false);
    n->setAnchorPoint({0.5f, 0.5f});
    n->setPosition({cx, cy});
    n->setRotation(rotDeg);
    return n;
}

static CCNode* makeRoundedBox(float w, float h, ccColor3B bgCol, GLubyte bgOp, ccColor3B borderCol, GLubyte borderOp, float pad = 1.4f) {
    auto root = CCNode::create();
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
    if (len <= 0.2f) return;
    parent->addChild(makeRotRectNode((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, len, thick, std::atan2(-dy, dx) * kRadToDeg, col, op), z);
}

// =========================================================
// OBJECT HELPERS & LIMIT-AWARE EMITTER
// =========================================================

struct DecoEmitter {
    std::string out;
    int count = 0;
    int limit = 0; // 0 = unlimited
    bool hitLimit = false;

    bool full() const { return limit > 0 && count >= limit; }
    void push(const std::string& s, bool force = false) {
        if (s.empty()) return;
        if (!force && limit > 0 && count >= limit) {
            hitLimit = true;
            return;
        }
        out += s;
        for (char c : s) {
            if (c == ';') ++count;
        }
    }
};

static void setChannelColor(LevelEditorLayer* editorLayer, int channelID, ccColor3B color, bool blending, float opacity = 1.f) {
    if (!editorLayer || !editorLayer->m_levelSettings || !editorLayer->m_levelSettings->m_effectManager) return;
    if (auto action = editorLayer->m_levelSettings->m_effectManager->getColorAction(channelID)) {
        action->m_fromColor = color;
        action->m_toColor = color;
        action->m_fromOpacity = opacity;
        action->m_toOpacity = opacity;
        action->m_blending = blending;
    }
}

static std::string makeColorTrigger(float x, float y, int ch, ccColor3B col, bool blending, float opacity, int layer) {
    return fmt::format(
        "1,899,2,{:.0f},3,{:.0f},7,{},8,{},9,{},10,0,17,{},20,{},23,{},35,{:.2f},57,{};",
        x, y, static_cast<int>(col.r), static_cast<int>(col.g), static_cast<int>(col.b),
        blending ? 1 : 0, layer, ch, opacity, kDecoGroupTag
    );
}

static std::string makeRotateTrigger(float x, float y, int targetG, int centerG, int times360, float duration, int layer) {
    return fmt::format(
        "1,1346,2,{:.1f},3,{:.1f},10,{:.1f},20,{},30,0,51,{},68,0,69,{},70,0,71,{},57,{};",
        x, y, duration, layer, targetG, times360, centerG, kDecoGroupTag
    );
}

static std::string makeMoveTrigger(float x, float y, int targetG, float dx, float dy, float duration, int layer, int easing = 1) {
    return fmt::format(
        "1,901,2,{:.1f},3,{:.1f},10,{:.1f},20,{},28,{:.0f},29,{:.0f},30,{},51,{},57,{};",
        x, y, duration, layer, dx, dy, easing, targetG, kDecoGroupTag
    );
}

static int parseMaxGroupInSaveStr(const char* s) {
    if (!s) return 0;
    int maxG = 0;
    const char* p = s;
    while (*p) {
        char* endKey = nullptr;
        long key = std::strtol(p, &endKey, 10);
        if (endKey == p || *endKey != ',') break;
        p = endKey + 1;
        const char* valStart = p;
        while (*p && *p != ',' && *p != ';') ++p;
        if (key == 51 || key == 71) {
            int g = static_cast<int>(std::strtol(valStart, nullptr, 10));
            if (g > maxG && g < 9950) maxG = g;
        } else if (key == 57) {
            const char* q = valStart;
            while (q < p) {
                char* endNum = nullptr;
                long g = std::strtol(q, &endNum, 10);
                if (endNum > q && g > maxG && g < 9950) maxG = static_cast<int>(g);
                if (!endNum || endNum >= p) break;
                q = (*endNum == '.') ? (endNum + 1) : p;
            }
        }
        if (*p == ',') ++p; else break;
    }
    return maxG;
}

static bool hasGroupInSaveStr(const char* s, int targetG) {
    if (!s) return false;
    const char* p = s;
    while (*p) {
        char* endKey = nullptr;
        long key = std::strtol(p, &endKey, 10);
        if (endKey == p || *endKey != ',') break;
        p = endKey + 1;
        const char* valStart = p;
        while (*p && *p != ',' && *p != ';') ++p;
        if (key == 57) {
            const char* q = valStart;
            while (q < p) {
                char* endNum = nullptr;
                long g = std::strtol(q, &endNum, 10);
                if (endNum > q && g == targetG) return true;
                if (!endNum || endNum >= p) break;
                q = (*endNum == '.') ? (endNum + 1) : p;
            }
        }
        if (*p == ',') ++p; else break;
    }
    return false;
}

static int findNextFreeGroupID(LevelEditorLayer* editorLayer) {
    static int s_lastAllocated = 100;
    int maxUsed = std::max(100, s_lastAllocated);
    if (editorLayer && editorLayer->m_objects) {
        int checked = 0;
        for (auto* obj : CCArrayExt<GameObject*>(editorLayer->m_objects)) {
            if (!obj || ++checked > 4000) break;
            auto gs = obj->getSaveString(editorLayer);
            if (!gs.empty()) {
                int g = parseMaxGroupInSaveStr(gs.c_str());
                if (g > maxUsed) maxUsed = g;
            }
        }
    }
    int next = maxUsed + 1;
    if (next > 9500) next = 101;
    s_lastAllocated = next;
    return next;
}

struct GroupAllocator {
    int nextG;
    int alloc() { int g = nextG++; if (nextG > 9900) nextG = 101; return g; }
};

struct ObjTransform {
    float cx, cy, rotDeg;
    bool flipX, flipY;
};

static CCPoint localToWorld(const ObjTransform& tr, float lx, float ly, float wx = 0.f, float wy = 0.f) {
    float fx = tr.flipX ? -lx : lx;
    float fy = tr.flipY ? -ly : ly;
    float rad = tr.rotDeg * kDegToRad;
    float c = std::cos(rad), sn = std::sin(rad);
    return {tr.cx + fx * c + fy * sn + wx, tr.cy - fx * sn + fy * c + wy};
}

static std::string makeWorldRect(float cx, float cy, float w, float h, float rotDeg, int zLayer, int zOrder, int colCh, int layer, const char* groups = "99") {
    if (w <= 0.15f || h <= 0.15f) return "";
    return fmt::format(
        "1,211,2,{:.2f},3,{:.2f},6,{:.2f},20,{},21,{},24,{},25,{},128,{:.3f},129,{:.3f},57,{};",
        cx, cy, rotDeg, layer, colCh, zLayer, zOrder, w / 30.f, h / 30.f, groups
    );
}

static std::string makeOrientedRect(const ObjTransform& tr, float lx, float ly, float w, float h, float localRot, int zLayer, int zOrder, int colCh, int layer, float wx = 0.f, float wy = 0.f, const char* groups = "99") {
    if (w <= 0.15f || h <= 0.15f) return "";
    CCPoint wp = localToWorld(tr, lx, ly, wx, wy);
    float r = (tr.flipX != tr.flipY) ? -localRot : localRot;
    return makeWorldRect(wp.x, wp.y, w, h, tr.rotDeg + r, zLayer, zOrder, colCh, layer, groups);
}

static std::string makeRectLocal(float cx, float cy, float rotDeg, float sx, float sy, float x0, float x1, float y0, float y1, int zLayer, int zOrder, int colCh, int layer, float wx = 0.f, float wy = 0.f, const char* groups = "99") {
    float w = (x1 - x0) * sx, h = (y1 - y0) * sy;
    if (w <= 0.15f || h <= 0.15f) return "";
    return makeOrientedRect({cx, cy, rotDeg, false, false}, (x0 + x1) * 0.5f * sx, (y0 + y1) * 0.5f * sy, w, h, 0.f, zLayer, zOrder, colCh, layer, wx, wy, groups);
}

static std::string makeDiamondLocal(float cx, float cy, float rotDeg, float sx, float sy, float lx, float ly, float size, int zLayer, int zOrder, int colCh, int layer) {
    float d = size * std::min(sx, sy);
    return makeOrientedRect({cx, cy, rotDeg, false, false}, lx * sx, ly * sy, d, d, 45.f, zLayer, zOrder, colCh, layer);
}

static void emitBeam(DecoEmitter& em, const ObjTransform& tr, float x0, float y0, float x1, float y1, float thick, int zLayer, int zOrder, int colCh, int layer, const char* groups = "99") {
    float dx = x1 - x0, dy = y1 - y0, len = std::hypot(dx, dy);
    if (len <= 0.2f) return;
    em.push(makeOrientedRect(tr, (x0 + x1) * 0.5f, (y0 + y1) * 0.5f, len, thick, std::atan2(-dy, dx) * kRadToDeg, zLayer, zOrder, colCh, layer, 0.f, 0.f, groups));
}

static bool isOrbObject(GameObject* obj) {
    if (!obj) return false;
    switch (obj->m_objectID) {
        case 36: case 84: case 141: case 1022: case 1330:
        case 1333: case 1704: case 1751: case 3004: case 1594:
            return true;
        default: return false;
    }
}

// Returns: 0=none, 1=gamemode(tall), 2=gravity(med), 3=mirror(med), 4=size(med), 5=dual(med), 6=speed(tall), 7=teleport(tall)
static int getPortalKind(GameObject* obj) {
    if (!obj) return 0;
    switch (obj->m_objectID) {
        case 12: case 13: case 47: case 111: case 660: case 745: case 1331: case 1933:
            return 1;
        case 10: case 11: case 2926:
            return 2;
        case 45: case 46:
            return 3;
        case 99: case 101:
            return 4;
        case 286: case 287:
            return 5;
        case 200: case 201: case 202: case 203: case 1334:
            return 6;
        case 747: case 749:
            return 7;
        default: return 0;
    }
}

static bool isSawObject(GameObject* obj) {
    if (!obj || isOrbObject(obj) || getPortalKind(obj) != 0) return false;
    int id = obj->m_objectID;
    return id == 88 || id == 89 || id == 98 || obj->m_objectType == GameObjectType::AnimatedHazard || obj->m_objectRadius > 0.f;
}

static void hideOriginalObject(GameObject* obj) {
    if (!obj) return;
    obj->m_isHide = true;
    obj->setOpacity(0);
    obj->setVisible(false);
}

// =========================================================
// DETAILED DECO GENERATORS
// =========================================================

static void appendGlowEdge(DecoEmitter& em, const ObjTransform& tr, float lx, float ly, float len, bool horiz, int layer, DetailLevel det) {
    if (det == DetailLevel::Minimal) return;
    em.push(makeOrientedRect(tr, lx, ly, horiz ? (len + 4.f) : 8.2f, horiz ? 8.2f : (len + 4.f), 0.f, 3, 20, 6, layer));
    if (det >= DetailLevel::Full)
        em.push(makeOrientedRect(tr, lx, ly, horiz ? (len + 2.f) : 4.0f, horiz ? 4.0f : (len + 2.f), 0.f, 3, 21, 7, layer));
    if (det == DetailLevel::Ultra)
        em.push(makeOrientedRect(tr, lx, ly, horiz ? (len + 6.f) : 13.f, horiz ? 13.f : (len + 6.f), 0.f, 3, 19, 10, layer));
}

static void appendSpikeDeco(DecoEmitter& em, const ObjTransform& tr, float rawW, float rawH, DetailLevel det, bool extrude3D, int layer) {
    float w = rawW + 0.6f, h = rawH + 0.6f, hw = w * 0.5f, hh = h * 0.5f;

    if (extrude3D) {
        int s = (det >= DetailLevel::Full) ? 7 : 5;
        float sdy = h / static_cast<float>(s);
        for (int i = 0; i < s - 1 && !em.full(); ++i) {
            float y0 = -hh + i * sdy, y1 = y0 + sdy;
            float shw = hw * ((hh - y1) / h);
            em.push(makeOrientedRect(tr, 0.f, (y0 + y1) * 0.5f, shw * 2.f + 0.1f, sdy + 0.35f, 0.f, 1, 5, 5, layer, 4.5f, -4.5f));
        }
    }

    int strips = (det == DetailLevel::Minimal) ? 8 : ((det == DetailLevel::Ultra) ? 18 : 13);
    float dy = h / static_cast<float>(strips);
    for (int i = 0; i < strips - 1 && !em.full(); ++i) {
        float y0 = -hh + i * dy, y1 = y0 + dy;
        float shw = hw * ((hh - y1) / h);
        int ch = (det >= DetailLevel::Full && i == strips / 3) ? 2 : 1;
        em.push(makeOrientedRect(tr, 0.f, (y0 + y1) * 0.5f, shw * 2.f + 0.18f, dy + 0.38f, 0.f, 3, 24, ch, layer));
    }

    float oxL = -hw + 0.5f, oxR = hw - 0.5f, oyB = -hh + 0.5f, oyT = hh - 0.5f;
    if (det != DetailLevel::Minimal) {
        emitBeam(em, tr, oxL, oyB, 0.f, oyT, 5.6f, 3, 22, 6, layer);
        emitBeam(em, tr, oxR, oyB, 0.f, oyT, 5.6f, 3, 22, 6, layer);
        emitBeam(em, tr, oxL, oyB, oxR, oyB, 6.2f, 3, 22, 6, layer);
        if (det >= DetailLevel::Full) {
            emitBeam(em, tr, oxL, oyB, 0.f, oyT, 2.8f, 3, 23, 7, layer);
            emitBeam(em, tr, oxR, oyB, 0.f, oyT, 2.8f, 3, 23, 7, layer);
            emitBeam(em, tr, oxL, oyB, oxR, oyB, 3.2f, 3, 23, 7, layer);
        }
    }
    emitBeam(em, tr, oxL, oyB, 0.f, oyT, 1.55f, 3, 27, 3, layer);
    emitBeam(em, tr, oxR, oyB, 0.f, oyT, 1.55f, 3, 27, 3, layer);
    emitBeam(em, tr, oxL, oyB, oxR, oyB, 1.65f, 3, 27, 3, layer);
    em.push(makeOrientedRect(tr, 0.f, oyT - 0.3f, 2.4f, 2.4f, 45.f, 3, 29, 17, layer));

    if (det != DetailLevel::Minimal) {
        float sc = 0.55f, cyOff = -hh * 0.17f;
        float ixL = -hw * sc, ixR = hw * sc, iyB = cyOff - hh * sc, iyT = cyOff + hh * sc;
        int cStrips = 5;
        float cdy = (iyT - iyB) / static_cast<float>(cStrips);
        for (int i = 0; i < cStrips - 1; ++i) {
            float y0 = iyB + i * cdy, y1 = y0 + cdy;
            float chw = ixR * ((iyT - y1) / (iyT - iyB));
            em.push(makeOrientedRect(tr, 0.f, (y0 + y1) * 0.5f, chw * 2.f, cdy + 0.2f, 0.f, 3, 25, 11, layer));
        }
        emitBeam(em, tr, ixL, iyB, 0.f, iyT, 1.0f, 3, 26, 4, layer);
        emitBeam(em, tr, ixR, iyB, 0.f, iyT, 1.0f, 3, 26, 4, layer);
        emitBeam(em, tr, ixL, iyB, ixR, iyB, 1.0f, 3, 26, 3, layer);

        if (det >= DetailLevel::Full) {
            for (int k = -1; k <= 1; ++k) {
                float hx = k * (w * 0.18f);
                emitBeam(em, tr, hx - 1.4f, -hh + 1.2f, hx + 1.4f, -hh + 4.4f, 0.7f, 3, 28, 4, layer);
            }
            em.push(makeOrientedRect(tr, 0.f, -hh * 0.34f, 3.2f, 3.2f, 45.f, 3, 28, 4, layer));
        }
        if (det == DetailLevel::Ultra) {
            emitBeam(em, tr, 0.f, iyT, 0.f, oyT - 1.8f, 0.7f, 3, 28, 17, layer);
            em.push(makeOrientedRect(tr, 0.f, -hh * 0.34f, 1.5f, 1.5f, 45.f, 3, 29, 17, layer));
        }
    }
}

static void appendSlopeDeco(DecoEmitter& em, const ObjTransform& tr, float rawW, float rawH, DetailLevel det, bool extrude3D, int layer) {
    float w = rawW + 0.6f, h = rawH + 0.6f, hw = w * 0.5f, hh = h * 0.5f;

    if (extrude3D) {
        int s = 6;
        float sdy = h / static_cast<float>(s);
        for (int i = 0; i < s - 1 && !em.full(); ++i) {
            float y0 = -hh + i * sdy, y1 = y0 + sdy;
            float xH = -hw + w * ((y1 + hh) / h);
            em.push(makeOrientedRect(tr, (xH + hw) * 0.5f, (y0 + y1) * 0.5f, (hw - xH) + 0.15f, sdy + 0.35f, 0.f, 1, 5, 5, layer, 4.5f, -4.5f));
        }
    }

    int strips = (det == DetailLevel::Minimal) ? 8 : ((det == DetailLevel::Ultra) ? 16 : 12);
    float dy = h / static_cast<float>(strips);
    for (int i = 0; i < strips - 1 && !em.full(); ++i) {
        float y0 = -hh + i * dy, y1 = y0 + dy;
        float xH = -hw + w * ((y1 + hh) / h);
        em.push(makeOrientedRect(tr, (xH + hw) * 0.5f, (y0 + y1) * 0.5f, (hw - xH) + 0.25f, dy + 0.35f, 0.f, 3, 20, (i % 4 == 1 && det >= DetailLevel::Full) ? 2 : 1, layer));
    }

    float xL = -hw + 0.5f, xR = hw - 0.5f, yB = -hh + 0.5f, yT = hh - 0.5f;
    if (det != DetailLevel::Minimal) {
        emitBeam(em, tr, xL, yB, xR, yT, 5.8f, 3, 18, 6, layer);
        emitBeam(em, tr, xL, yB, xR, yB, 5.2f, 3, 18, 6, layer);
        emitBeam(em, tr, xR, yB, xR, yT, 5.2f, 3, 18, 6, layer);
        if (det >= DetailLevel::Full) {
            emitBeam(em, tr, xL, yB, xR, yT, 3.0f, 3, 19, 7, layer);
        }
    }
    emitBeam(em, tr, xL, yB, xR, yT, 1.8f, 3, 22, 3, layer);
    emitBeam(em, tr, xL, yB, xR, yT, 0.75f, 3, 23, 17, layer);
    emitBeam(em, tr, xL, yB, xR, yB, 1.5f, 3, 22, 3, layer);
    emitBeam(em, tr, xR, yB, xR, yT, 1.5f, 3, 22, 3, layer);

    if (det >= DetailLevel::Full) {
        for (int k = 0; k < 3; ++k) {
            float hx = -hw * 0.08f + k * (w * 0.19f);
            emitBeam(em, tr, hx - 1.6f, -hh + 1.2f, hx + 1.6f, -hh + 4.4f, 0.75f, 3, 24, 4, layer);
        }
        em.push(makeOrientedRect(tr, hw * 0.42f, -hh * 0.36f, 4.4f, 4.4f, 45.f, 3, 24, 3, layer));
        em.push(makeOrientedRect(tr, hw * 0.42f, -hh * 0.36f, 2.1f, 2.1f, 45.f, 3, 25, 17, layer));
    }
}

static void appendSawDeco(DecoEmitter& em, const ObjTransform& tr, float radius, DetailLevel det, GroupAllocator& ga, int sawIdx, int layer) {
    float r = std::max(9.f, radius * 1.02f);
    int targetG = ga.alloc();
    int centerG = ga.alloc();
    std::string grp = fmt::format("{}.{}", kDecoGroupTag, targetG);
    std::string grpPiv = fmt::format("{}.{}.{}", kDecoGroupTag, targetG, centerG);
    const char* gp = grp.c_str();

    if (r <= 24.f) {
        float hexR = r * 0.56f;
        for (int i = 0; i < 3; ++i)
            em.push(makeOrientedRect(tr, 0.f, 0.f, hexR * 1.732f, hexR, i * 60.f, 3, 23, 11, layer, 0.f, 0.f, gp));
        auto tri = [&](float phase, float thk, int zO, int ch) {
            for (int e = 0; e < 3; ++e) {
                float a0 = (phase + e * 120.f) * kDegToRad;
                float a1 = (phase + (e + 1) * 120.f) * kDegToRad;
                emitBeam(em, tr, std::cos(a0) * r, std::sin(a0) * r, std::cos(a1) * r, std::sin(a1) * r, thk, 3, zO, ch, layer, gp);
            }
        };
        if (det != DetailLevel::Minimal) {
            tri(90.f, 5.4f, 21, 6);
            tri(270.f, 5.4f, 21, 6);
            if (det >= DetailLevel::Full) {
                tri(90.f, 2.8f, 22, 7);
                tri(270.f, 2.8f, 22, 7);
            }
        }
        tri(90.f, 1.55f, 26, 3);
        tri(270.f, 1.55f, 26, 3);
        tri(90.f, 0.65f, 27, 17);
        tri(270.f, 0.65f, 27, 17);
        if (det >= DetailLevel::Full)
            em.push(makeOrientedRect(tr, 0.f, 0.f, r * 0.36f, r * 0.36f, 45.f, 3, 28, 4, layer, 0.f, 0.f, gp));
    } else {
        if (det != DetailLevel::Minimal) {
            for (int i = 0; i < 6; ++i)
                em.push(makeOrientedRect(tr, 0.f, 0.f, r * 2.02f, r * 0.56f, i * 30.f, 3, 21, 6, layer, 0.f, 0.f, gp));
            if (det >= DetailLevel::Full)
                for (int i = 0; i < 6; ++i)
                    em.push(makeOrientedRect(tr, 0.f, 0.f, r * 1.76f, r * 0.42f, i * 30.f, 3, 22, 7, layer, 0.f, 0.f, gp));
        }
        int teeth = (det == DetailLevel::Ultra) ? 16 : 12;
        float tStep = 360.f / static_cast<float>(teeth);
        for (int i = 0; i < teeth && !em.full(); ++i) {
            float ang = i * tStep, rad = ang * kDegToRad;
            float tooth = r * 0.34f;
            em.push(makeOrientedRect(tr, std::cos(rad) * (r * 0.72f), std::sin(rad) * (r * 0.72f), tooth, tooth, 45.f - ang, 3, 25, 3, layer, 0.f, 0.f, gp));
            if (det >= DetailLevel::Full)
                em.push(makeOrientedRect(tr, std::cos(rad) * (r * 0.80f), std::sin(rad) * (r * 0.80f), tooth * 0.56f, tooth * 0.56f, 45.f - ang, 3, 26, 17, layer, 0.f, 0.f, gp));
        }
        float ir = r * 0.58f, cr = r * 0.42f;
        for (int i = 0; i < 6; ++i) {
            em.push(makeOrientedRect(tr, 0.f, 0.f, ir * 1.88f, ir * 0.92f, i * 30.f, 3, 24, 1, layer, 0.f, 0.f, gp));
            em.push(makeOrientedRect(tr, 0.f, 0.f, cr * 1.88f, cr * 0.92f, i * 30.f, 3, 27, 11, layer, 0.f, 0.f, gp));
        }
        if (det >= DetailLevel::Full) {
            for (int i = 0; i < 4; ++i)
                em.push(makeOrientedRect(tr, 0.f, 0.f, cr * 1.55f, 1.4f, i * 45.f, 3, 28, 3, layer, 0.f, 0.f, gp));
        }
    }

    em.push(makeOrientedRect(tr, 0.f, 0.f, 1.8f, 1.8f, 45.f, 3, 29, 17, layer, 0.f, 0.f, grpPiv.c_str()));
    em.push(makeRotateTrigger(std::max(0.f, tr.cx - 350.f), tr.cy + 12.f, targetG, centerG, (sawIdx % 2 == 0) ? 180 : -180, 300.f, layer));
}

// Upgraded Orb deco: multi-layer rotating halo, inner counter-ring, corner diamond pips, soft aura
static void appendOrbDeco(DecoEmitter& em, float cx, float cy, float scale, DetailLevel det, GroupAllocator& ga, int layer) {
    float r = 18.5f * std::max(0.5f, scale);
    int gOuter = ga.alloc();
    int gInner = ga.alloc();
    int gPiv = ga.alloc();
    std::string grpO = fmt::format("{}.{}", kDecoGroupTag, gOuter);
    std::string grpI = fmt::format("{}.{}", kDecoGroupTag, gInner);
    std::string grpP = fmt::format("{}.{}.{}.{}", kDecoGroupTag, gOuter, gInner, gPiv);

    // Subtle soft glow disc behind orb
    if (det != DetailLevel::Minimal) {
        for (int i = 0; i < 4; ++i)
            em.push(makeWorldRect(cx, cy, r * 2.2f, r * 1.1f, i * 45.f, 3, 18, 6, layer, grpO.c_str()));
    }

    int segs = (det == DetailLevel::Ultra) ? 16 : 12;
    float dt = (2.f * kPi) / static_cast<float>(segs);
    for (int i = 0; i < segs && !em.full(); ++i) {
        float ang = i * dt;
        float px = cx + std::cos(ang) * r;
        float py = cy + std::sin(ang) * r;
        float rot = -(ang * kRadToDeg + 90.f);
        float len = r * dt * 0.78f; // segmented cyber reticle feel
        if (det >= DetailLevel::Medium)
            em.push(makeWorldRect(px, py, len * 1.15f, 4.2f, rot, 3, 21, 6, layer, grpO.c_str()));
        em.push(makeWorldRect(px, py, len, 1.35f, rot, 3, 24, (i & 1) ? 4 : 3, layer, grpO.c_str()));
    }

    // Inner counter-rotating sharp halo
    if (det >= DetailLevel::Full) {
        float ri = r * 0.68f;
        for (int i = 0; i < 8; ++i) {
            float ang = i * 45.f * kDegToRad;
            float px = cx + std::cos(ang) * ri;
            float py = cy + std::sin(ang) * ri;
            em.push(makeWorldRect(px, py, 6.2f, 0.9f, -(i * 45.f + 90.f), 3, 25, 17, layer, grpI.c_str()));
        }
        // 4 outer diamond satellite pips
        for (int i = 0; i < 4; ++i) {
            float ang = i * 90.f * kDegToRad;
            em.push(makeWorldRect(cx + std::cos(ang) * (r + 5.5f), cy + std::sin(ang) * (r + 5.5f), 3.4f, 3.4f, 45.f, 3, 26, 17, layer, grpO.c_str()));
            if (det == DetailLevel::Ultra)
                em.push(makeWorldRect(cx + std::cos(ang + 0.785f) * (r + 3.5f), cy + std::sin(ang + 0.785f) * (r + 3.5f), 2.1f, 2.1f, 45.f, 3, 26, 3, layer, grpI.c_str()));
        }
    }

    // If original orb is hidden, draw crisp glowing inner core orb so player can still read it!
    if (g_cfg.hideOrbs) {
        for (int i = 0; i < 4; ++i)
            em.push(makeWorldRect(cx, cy, r * 0.85f, r * 0.45f, i * 45.f, 3, 22, 8, layer, grpO.c_str()));
        em.push(makeWorldRect(cx, cy, r * 0.45f, r * 0.45f, 45.f, 3, 23, 17, layer, grpO.c_str()));
    }

    em.push(makeWorldRect(cx, cy, 1.0f, 1.0f, 0.f, -3, -50, 11, layer, grpP.c_str()));
    em.push(makeRotateTrigger(std::max(0.f, cx - 350.f), cy + 16.f, gOuter, gPiv, 90, 220.f, layer));
    if (det >= DetailLevel::Full)
        em.push(makeRotateTrigger(std::max(0.f, cx - 350.f), cy + 32.f, gInner, gPiv, -140, 220.f, layer));
}

// Upgraded Portal deco: vertical glowing energy gate, top/bottom arch emitters, floating chevrons
static void appendPortalDeco(DecoEmitter& em, const ObjTransform& tr, int portalKind, float scaleY, DetailLevel det, GroupAllocator& ga, int layer) {
    bool isTall = (portalKind == 1 || portalKind == 6 || portalKind == 7);
    float hh = (isTall ? 44.f : 31.f) * std::max(0.55f, scaleY);
    float hw = (portalKind == 6) ? 14.f : 18.f;
    int colMain = (portalKind == 1 || portalKind == 7) ? 3 : ((portalKind == 2 || portalKind == 4) ? 8 : 4);

    // Dual ambient glow columns behind portal
    if (det != DetailLevel::Minimal) {
        em.push(makeOrientedRect(tr, 0.f, 0.f, hw * 2.1f, hh * 2.05f, 0.f, -2, -10, 6, layer));
        em.push(makeOrientedRect(tr, 0.f, 0.f, hw * 1.15f, hh * 1.92f, 0.f, -2, -8, 10, layer));
    }

    // Left & right sleek neon frame rails
    for (int side = -1; side <= 1; side += 2) {
        float sx = side * hw;
        if (det >= DetailLevel::Medium)
            em.push(makeOrientedRect(tr, sx, 0.f, 5.2f, hh * 1.9f, 0.f, 3, 21, 6, layer));
        em.push(makeOrientedRect(tr, sx, 0.f, 1.8f, hh * 1.85f, 0.f, 3, 25, colMain, layer));
        em.push(makeOrientedRect(tr, sx + side * 0.4f, 0.f, 0.7f, hh * 1.75f, 0.f, 3, 26, 17, layer));
        // Side anchor brackets
        if (det >= DetailLevel::Full) {
            for (int yk = -1; yk <= 1; yk += 2) {
                em.push(makeOrientedRect(tr, sx + side * 3.8f, yk * hh * 0.45f, 4.6f, 1.2f, 0.f, 3, 26, 4, layer));
                em.push(makeOrientedRect(tr, sx + side * 6.5f, yk * hh * 0.45f, 2.8f, 2.8f, 45.f, 3, 27, 17, layer));
            }
        }
    }

    // Top & bottom glowing arch emitter caps
    for (int top = -1; top <= 1; top += 2) {
        float sy = top * hh;
        em.push(makeOrientedRect(tr, 0.f, sy, hw * 2.45f, 4.2f, 0.f, 3, 25, 11, layer));
        em.push(makeOrientedRect(tr, 0.f, sy, hw * 2.35f, 2.0f, 0.f, 3, 26, colMain, layer));
        em.push(makeOrientedRect(tr, 0.f, sy + top * 2.5f, hw * 1.6f, 1.2f, 0.f, 3, 27, 17, layer));
        // Crown diamond emitter
        if (det >= DetailLevel::Medium) {
            em.push(makeOrientedRect(tr, 0.f, sy + top * 6.5f, 5.2f, 5.2f, 45.f, 3, 26, colMain, layer));
            em.push(makeOrientedRect(tr, 0.f, sy + top * 6.5f, 2.4f, 2.4f, 45.f, 3, 27, 17, layer));
        }
        // Angled side flare fins
        if (det >= DetailLevel::Full) {
            for (int side = -1; side <= 1; side += 2)
                emitBeam(em, tr, side * hw * 0.95f, sy, side * (hw + 7.5f), sy - top * 8.5f, 1.4f, 3, 26, 4, layer);
        }
    }

    // Speed portal chevrons / subtle inner shimmer
    if (portalKind == 6 && det >= DetailLevel::Medium) {
        for (int k = -1; k <= 1; ++k) {
            float cy = k * 14.f;
            emitBeam(em, tr, -5.f, cy + 5.f, 4.f, cy, 1.5f, 3, 27, 17, layer);
            emitBeam(em, tr, -5.f, cy - 5.f, 4.f, cy, 1.5f, 3, 27, 17, layer);
        }
    } else if (det == DetailLevel::Ultra) {
        int fg = ga.alloc();
        std::string fgrp = fmt::format("{}.{}", kDecoGroupTag, fg);
        for (int i = 0; i < 4; ++i)
            em.push(makeOrientedRect(tr, (i - 1.5f) * 8.f, -hh * 0.55f + (i & 1) * 18.f, 2.4f, 2.4f, 45.f, 3, 24, 17, layer, 0.f, 0.f, fgrp.c_str()));
        em.push(makeMoveTrigger(std::max(0.f, tr.cx - 320.f), tr.cy + 40.f, fg, 0.f, hh * 0.9f, 5.5f, layer, 1));
    }
}

// Gargantua-style smooth black hole
static void appendBlackHole(DecoEmitter& em, float cx, float cy, float radius, GroupAllocator& ga, float trigXBase, int layer) {
    int moveG = ga.alloc();
    std::string grp = fmt::format("{}.{}", kDecoGroupTag, moveG);
    const char* gp = grp.c_str();
    const float tiltRad = -8.f * kDegToRad, tc = std::cos(tiltRad), ts = std::sin(tiltRad);

    auto seg = [&](float rx, float ry, float tRad, float dt, float thick, int zO, int ch, float mul = 1.15f) {
        float px = rx * std::cos(tRad), py = ry * std::sin(tRad);
        float dx = -rx * std::sin(tRad), dy = ry * std::cos(tRad);
        float wx = cx + px * tc + py * ts, wy = cy - px * ts + py * tc;
        float tx = dx * tc + dy * ts, ty = -dx * ts + dy * tc;
        em.push(makeWorldRect(wx, wy, std::hypot(tx, ty) * dt * mul, thick, std::atan2(-ty, tx) * kRadToDeg, -3, zO, ch, layer, gp));
    };
    auto disc = [&](float r, int slices, int zO, int ch) {
        float hs = kPi / (2.f * static_cast<float>(slices));
        float w = 2.f * r * std::cos(hs), h = 2.f * r * std::sin(hs) * 1.03f;
        float step = 180.f / static_cast<float>(slices);
        for (int i = 0; i < slices && !em.full(); ++i)
            em.push(makeWorldRect(cx, cy, w, h, i * step, -3, zO, ch, layer, gp));
    };

    disc(radius * 2.05f, 10, -52, 10);
    disc(radius * 1.50f, 12, -50, 6);

    const int ringSegs = 28;
    const float rDt = (2.f * kPi) / static_cast<float>(ringSegs);
    for (int i = 0; i < ringSegs && !em.full(); ++i) {
        float t = i * rDt;
        seg(radius * 1.06f, radius * 1.22f, t, rDt, radius * 0.34f, -38, 6, 1.12f);
        seg(radius * 1.16f, radius * 1.30f, t, rDt, radius * 0.026f, -36, 3, 1.20f);
        seg(radius * 0.98f, radius * 1.12f, t, rDt, radius * 0.16f, -34, 7, 1.12f);
        seg(radius * 0.94f, radius * 1.06f, t, rDt, radius * 0.062f, -32, 4, 1.22f);
        seg(radius * 0.94f, radius * 1.06f, t, rDt, radius * 0.030f, -31, 17, 1.22f);
    }

    const int diskSegs = 36;
    const float dDt = (2.f * kPi) / static_cast<float>(diskSegs);
    for (int i = 0; i < diskSegs && !em.full(); ++i) {
        float t = (static_cast<float>(i) + 0.5f) * dDt;
        bool front = (std::sin(t) < 0.f);
        float ds = front ? 1.16f : 0.92f;
        seg(radius * 2.75f, radius * 0.44f, t, dDt, radius * 0.44f * ds, front ? -18 : -46, 6, 1.12f);
        seg(radius * 2.40f, radius * 0.36f, t, dDt, radius * 0.24f * ds, front ? -16 : -44, 7, 1.12f);
        seg(radius * 2.15f, radius * 0.30f, t, dDt, radius * 0.11f * ds, front ? -14 : -42, 4, 1.22f);
        seg(radius * 1.98f, radius * 0.25f, t, dDt, radius * 0.052f * ds, front ? -12 : -40, 17, 1.22f);
    }

    disc(radius * 0.80f, 16, -24, 11);
    const int pSegs = 24;
    const float pDt = (2.f * kPi) / static_cast<float>(pSegs);
    for (int i = 0; i < pSegs && !em.full(); ++i) {
        float t = i * pDt;
        seg(radius * 0.82f, radius * 0.84f, t, pDt, radius * 0.046f, -22, 4, 1.22f);
        seg(radius * 0.82f, radius * 0.84f, t, pDt, radius * 0.022f, -21, 17, 1.22f);
    }

    em.push(makeMoveTrigger(std::max(0.f, trigXBase), cy + 72.f, moveG, 0.f, 18.f, 6.5f, layer, 1));
}

static void appendSwimmingFish(DecoEmitter& em, float cx, float cy, float size, bool right, int variant, GroupAllocator& ga, float trigX, int layer) {
    float u = size / 36.f, d = right ? 1.f : -1.f;
    int swimG = ga.alloc(), bubG = ga.alloc();
    std::string grp = fmt::format("{}.{}", kDecoGroupTag, swimG);
    std::string bGrp = fmt::format("{}.{}", kDecoGroupTag, bubG);
    auto part = [&](float lx, float ly, float w, float h, float rot, int zO, int ch, const char* g) {
        em.push(makeWorldRect(cx + d * lx, cy + ly, w, h, d * rot, -3, zO, ch, layer, g));
    };
    part(-21.f * u, 5.2f * u, 13.f * u, 5.5f * u, -28.f, -42, 8, grp.c_str());
    part(-21.f * u, -5.2f * u, 13.f * u, 5.5f * u, 28.f, -42, 8, grp.c_str());
    part(-2.f * u, 9.8f * u, 11.5f * u, 4.6f * u, -14.f, -42, 9, grp.c_str());
    part(0.f, 0.f, 22.f * u, 15.f * u, 0.f, -40, 8, grp.c_str());
    part(10.5f * u, 0.f, 10.6f * u, 10.6f * u, 45.f, -40, 8, grp.c_str());
    part(-10.5f * u, 0.f, 10.6f * u, 10.6f * u, 45.f, -40, 8, grp.c_str());
    if (variant == 0) {
        part(-0.5f * u, 0.f, 3.8f * u, 15.6f * u, 0.f, -39, 9, grp.c_str());
        part(6.8f * u, 0.f, 2.6f * u, 12.2f * u, 0.f, -39, 9, grp.c_str());
    } else {
        part(-1.f * u, 0.f, 16.f * u, 2.2f * u, -6.f, -39, 9, grp.c_str());
    }
    part(11.0f * u, 2.2f * u, 3.8f * u, 3.8f * u, 45.f, -37, 9, grp.c_str());
    part(11.7f * u, 2.2f * u, 2.0f * u, 2.0f * u, 45.f, -36, 11, grp.c_str());
    part(20.5f * u, 5.5f * u, 3.4f * u, 3.4f * u, 45.f, -38, 9, bGrp.c_str());
    part(24.5f * u, 10.5f * u, 2.2f * u, 2.2f * u, 45.f, -38, 9, bGrp.c_str());

    float tx = std::max(0.f, trigX);
    em.push(makeMoveTrigger(tx, cy + 28.f, swimG, right ? 185.f : -140.f, (variant == 1) ? 14.f : -8.f, 11.5f, layer, 1));
    em.push(makeMoveTrigger(tx, cy + 48.f, bubG, right ? 18.f : -14.f, 54.f, 6.5f, layer, 1));
}

static void appendCustomBackground(DecoEmitter& em, const ColorPalette& pal, BgStyle reqBg, float minX, float maxX, float minY, float maxY, int layer) {
    float bgX0 = minX - 580.f, bgX1 = maxX + 580.f;
    float bgW = bgX1 - bgX0, bgCX = (bgX0 + bgX1) * 0.5f;
    float bgY0 = (minY < 0.f) ? (minY - 180.f) : 0.f;
    float bgY1 = std::max(400.f, maxY + 360.f), bgH = bgY1 - bgY0;

    BgStyle st = reqBg;
    if (st == BgStyle::Matched) {
        if (pal.hasBlackHole || g_cfg.pattern == DecoPattern::BlackHole) st = BgStyle::VoidVortex;
        else if (pal.isAquatic || g_cfg.pattern == DecoPattern::FishScale) st = BgStyle::AquaticRays;
        else if (g_cfg.pattern == DecoPattern::FuelRod || g_cfg.pattern == DecoPattern::NeonGrid) st = BgStyle::CyberGrid;
        else if (pal.isHell || g_cfg.pattern == DecoPattern::Anathema) st = BgStyle::AccentFrame;
        else st = BgStyle::Starfield;
    }

    if (st == BgStyle::MinimalDark) {
        em.push(makeWorldRect(bgCX, bgY0 + bgH * 0.5f, bgW, bgH, 0.f, -3, -90, 1000, layer));
        return;
    }

    const int bandCh[5] = {1000, 12, 13, 14, 15};
    float bH = bgH / 5.f;
    for (int i = 0; i < 5; ++i)
        em.push(makeWorldRect(bgCX, bgY0 + (i + 0.5f) * bH, bgW, bH + 2.f, 0.f, -3, -90 + i, bandCh[i], layer));

    int spans = std::clamp(static_cast<int>(std::ceil(bgW / 240.f)), 4, 14);
    float stepX = bgW / static_cast<float>(spans);

    if (st == BgStyle::AccentFrame) {
        em.push(makeWorldRect(bgCX, bgY0 + 18.f, bgW, 2.2f, 0.f, -3, -68, 3, layer));
        em.push(makeWorldRect(bgCX, bgY1 - 18.f, bgW, 2.2f, 0.f, -3, -68, 3, layer));
        for (int i = 0; i < spans && !em.full(); ++i) {
            float px = bgX0 + (i + 0.5f) * stepX;
            float pw = 40.f + ((i * 31) % 40);
            float ph = 95.f + ((i * 67) % 140);
            em.push(makeWorldRect(px, bgY0 + ph * 0.5f, pw, ph, 0.f, -3, -74, 12, layer));
            em.push(makeWorldRect(px, bgY0 + ph, pw, 2.2f, 0.f, -3, -70, 10, layer));
            em.push(makeWorldRect(px + ((i * 59) % 120) - 60.f, bgY0 + 70.f + ((i * 83) % 180), 4.6f, 4.6f, 45.f, -3, -62, 4, layer));
        }
    } else if (st == BgStyle::CyberGrid) {
        for (float gx = bgX0; gx <= bgX1 && !em.full(); gx += 90.f)
            em.push(makeWorldRect(gx, bgY0 + bgH * 0.5f, 1.4f, bgH, 0.f, -3, -74, 10, layer));
        for (float gy = bgY0; gy <= bgY1 && !em.full(); gy += 90.f)
            em.push(makeWorldRect(bgCX, gy, bgW, 1.4f, 0.f, -3, -74, 10, layer));
        for (int i = 0; i < spans && !em.full(); ++i) {
            float px = bgX0 + (i + 0.5f) * stepX;
            em.push(makeWorldRect(px, bgY0 + bgH * 0.5f, 24.f, bgH, 0.f, -3, -76, 12, layer));
            em.push(makeWorldRect(px + 30.f, bgY0 + 80.f + ((i * 71) % 180), 6.f, 6.f, 0.f, -3, -62, 3, layer));
        }
    } else if (st == BgStyle::VoidVortex) {
        for (int i = 0; i < spans && !em.full(); ++i) {
            float px = bgX0 + (i + 0.5f) * stepX;
            if (i % 2 == 0)
                em.push(makeWorldRect(px + 25.f, bgY0 + bgH * 0.55f, 220.f, 22.f, -24.f, -3, -68, 10, layer));
            float sx = px + ((i * 53) % 110) - 55.f;
            float sy = bgY0 + bgH * 0.35f + ((i * 89) % 180);
            float sz = (i % 3 == 0) ? 4.4f : 2.5f;
            em.push(makeWorldRect(sx, sy, sz, sz, 45.f, -3, -64, (i % 3 == 0) ? 17 : 7, layer));
        }
    } else if (st == BgStyle::AquaticRays) {
        for (int i = 0; i < spans && !em.full(); ++i) {
            float px = bgX0 + (i + 0.5f) * stepX;
            if (i % 2 == 0)
                em.push(makeWorldRect(px, bgY0 + bgH * 0.52f, 40.f, bgH * 1.35f, (i % 4 == 0) ? 14.f : 9.f, -3, -74, 10, layer));
            float kh = 54.f + ((i * 53) % 68);
            em.push(makeWorldRect(px - 22.f, bgY0 + kh * 0.5f, 11.f, kh, 6.f, -3, -72, 12, layer));
            em.push(makeWorldRect(px + ((i * 47) % 100) - 50.f, bgY0 + 60.f + ((i * 83) % 175), 4.2f, 4.2f, 45.f, -3, -64, 9, layer));
        }
    } else { // Starfield
        for (int i = 0; i < spans * 2 && !em.full(); ++i) {
            float sx = bgX0 + ((i * 137) % std::max(100, static_cast<int>(bgW)));
            float sy = bgY0 + 28.f + ((i * 97) % std::max(100, static_cast<int>(bgH - 56.f)));
            float sz = (i % 4 == 0) ? 4.6f : 2.6f;
            em.push(makeWorldRect(sx, sy, sz, sz, 45.f, -3, -64, (i % 3 == 0) ? 17 : 7, layer));
        }
    }
}

struct SolidInfo {
    GameObject* obj;
    float x, y, rot, sx, sy;
};
struct CellKey {
    int x, y;
    bool operator==(const CellKey& o) const { return x == o.x && y == o.y; }
};
struct CellKeyHash {
    size_t operator()(const CellKey& k) const { return (static_cast<size_t>(k.x) * 73856093u) ^ (static_cast<size_t>(k.y) * 19349663u); }
};

struct DecoCounts {
    int blocks = 0, slopes = 0, spikes = 0, saws = 0, orbs = 0, portals = 0;
    int bh = 0, fish = 0, totalObjs = 0;
    bool builtBG = false, hitLimit = false;
};

static DecoPattern resolveAutoPattern(int gx, int gy, bool hasT, bool hasB, const ColorPalette& pal) {
    if (g_cfg.pattern != DecoPattern::Auto) return g_cfg.pattern;
    if (pal.isAquatic) return DecoPattern::FishScale;
    if (pal.hasBlackHole) return DecoPattern::BlackHole;
    if (pal.isHell) return DecoPattern::Anathema;
    int h = std::abs((gx * 31) ^ (gy * 17)) % 12;
    if (hasT && hasB) return DecoPattern::FuelRod;
    if (!hasB && (h % 3 == 0)) return DecoPattern::Hatch;
    if (!hasT && h == 1) return DecoPattern::TopBar;
    if (h == 2) return DecoPattern::Shutter;
    if (h == 3) return DecoPattern::TPanel;
    if (h == 4) return DecoPattern::Pin;
    if (h == 5) return DecoPattern::NeonGrid;
    if (h == 6) return DecoPattern::Crystal;
    if (h == 7 || h == 8) return DecoPattern::Frame;
    if (h == 9) return DecoPattern::Bevel;
    return DecoPattern::Flat;
}

static std::string buildAutoDecoString(CCArray* selectedObjs, LevelEditorLayer* editorLayer, DecoCounts& counts) {
    counts = {};
    ColorPalette pal = getActivePalette();
    int layer = g_cfg.layer;
    bool spawnBH = g_cfg.spawnFX && (pal.hasBlackHole || g_cfg.pattern == DecoPattern::BlackHole);
    bool spawnFish = g_cfg.spawnFX && (pal.isAquatic || g_cfg.pattern == DecoPattern::FishScale);

    DecoEmitter em;
    em.limit = g_cfg.objectLimit;
    em.out.reserve(32768);

    // Force-emit color triggers first so palette always applies
    int trigIdx = 0;
    auto pushCol = [&](int ch, ccColor3B col, bool blend, float op = 1.f) {
        setChannelColor(editorLayer, ch, col, blend, op);
        em.push(makeColorTrigger(0.f, 380.f + (trigIdx++ * 18.f), ch, col, blend, op, layer), true);
    };
    if (editorLayer) {
        pushCol(1, pal.block, false, 1.f);
        pushCol(2, pal.inner, false, 1.f);
        pushCol(3, pal.trim, false, 1.f);
        pushCol(4, pal.accent, false, 1.f);
        pushCol(5, pal.shadow, false, 1.f);
        pushCol(6, blendColor(pal.trim, pal.accent, 0.35f), true, pal.isDark ? 0.22f : 0.14f);
        pushCol(7, blendColor(pal.accent, {255,255,255}, 0.28f), true, pal.isDark ? 0.44f : 0.26f);
        pushCol(8, pal.alt1, false, 1.f);
        pushCol(9, pal.alt2, false, 1.f);
        pushCol(10, blendColor(pal.trim, pal.alt2, 0.3f), true, pal.isDark ? 0.15f : 0.09f);
        pushCol(11, {0,0,0}, false, 1.f);
        pushCol(17, blendColor(pal.accent, {255,255,255}, 0.82f), false, 1.f);
        if (g_cfg.bgEnabled) {
            pushCol(1000, pal.bg, false, 1.f);
            pushCol(12, blendColor(pal.bg, pal.bgTop, 0.24f), false, 1.f);
            pushCol(13, blendColor(pal.bg, pal.bgTop, 0.48f), false, 1.f);
            pushCol(14, blendColor(pal.bg, pal.bgTop, 0.72f), false, 1.f);
            pushCol(15, pal.bgTop, false, 1.f);
            pushCol(1001, pal.ground1, false, 1.f);
            pushCol(1002, pal.line, false, 1.f);
            pushCol(1009, pal.ground2, false, 1.f);
        }
    }

    std::vector<SolidInfo> solids;
    std::unordered_map<CellKey, std::vector<size_t>, CellKeyHash> grid;
    std::vector<GameObject*> slopes, spikes, saws, orbs, portals;

    float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
    auto expB = [&](float x, float y) { minX = std::min(minX, x); maxX = std::max(maxX, x); minY = std::min(minY, y); maxY = std::max(maxY, y); };

    for (auto* obj : CCArrayExt<GameObject*>(selectedObjs)) {
        if (!obj || obj->m_objectID == 31) continue;
        CCPoint p = obj->getPosition();
        if (getPortalKind(obj) != 0) {
            if (g_cfg.doPortals) { portals.push_back(obj); expB(p.x, p.y); }
        } else if (isOrbObject(obj)) {
            if (g_cfg.doOrbs) { orbs.push_back(obj); expB(p.x, p.y); }
        } else if (obj->m_objectType == GameObjectType::Solid) {
            if (g_cfg.doBlocks) {
                float sx = std::max(0.15f, std::abs(obj->getScaleX()));
                float sy = std::max(0.15f, std::abs(obj->getScaleY()));
                size_t idx = solids.size();
                solids.push_back({obj, p.x, p.y, obj->getRotation(), sx, sy});
                grid[{static_cast<int>(std::floor(p.x / 30.f)), static_cast<int>(std::floor(p.y / 30.f))}].push_back(idx);
                expB(p.x, p.y);
            }
        } else if (obj->m_objectType == GameObjectType::Slope) {
            if (g_cfg.doSlopes) { slopes.push_back(obj); expB(p.x, p.y); }
        } else if (obj->m_objectType == GameObjectType::Hazard || obj->m_objectType == GameObjectType::AnimatedHazard) {
            if (isSawObject(obj)) {
                if (g_cfg.doSaws) { saws.push_back(obj); expB(p.x, p.y); }
            } else {
                if (g_cfg.doSpikes) { spikes.push_back(obj); expB(p.x, p.y); }
            }
        }
    }

    counts.blocks = static_cast<int>(solids.size());
    counts.slopes = static_cast<int>(slopes.size());
    counts.spikes = static_cast<int>(spikes.size());
    counts.saws = static_cast<int>(saws.size());
    counts.orbs = static_cast<int>(orbs.size());
    counts.portals = static_cast<int>(portals.size());

    if (solids.empty() && slopes.empty() && spikes.empty() && saws.empty() && orbs.empty() && portals.empty())
        return "";

    GroupAllocator ga{findNextFreeGroupID(editorLayer)};

    if (g_cfg.bgEnabled && !em.full()) {
        appendCustomBackground(em, pal, g_cfg.bgStyle, minX, maxX, minY, maxY, layer);
        counts.builtBG = true;
    }

    if (spawnBH && !em.full()) {
        float spanW = maxX - minX;
        int cnt = (spanW < 950.f) ? 1 : ((spanW < 1850.f) ? 2 : 3);
        float cy = std::max(175.f, (minY + maxY) * 0.5f + 68.f);
        float rad = (cnt == 1) ? 74.f : 62.f;
        for (int i = 0; i < cnt && !em.full(); ++i) {
            float t = (cnt == 1) ? 0.5f : (static_cast<float>(i) + 0.5f) / static_cast<float>(cnt);
            float bx = minX + spanW * t;
            appendBlackHole(em, bx, cy + ((i & 1) ? -20.f : 16.f), rad, ga, bx - 420.f, layer);
        }
        counts.bh = cnt;
    }

    if (spawnFish && !em.full()) {
        float spanW = maxX - minX;
        int cnt = std::clamp(static_cast<int>(std::ceil(spanW / 240.f)) + 2, 3, 6);
        float by = std::max(95.f, minY + 45.f);
        for (int i = 0; i < cnt && !em.full(); ++i) {
            float fx = minX + spanW * ((static_cast<float>(i) + 0.5f) / static_cast<float>(cnt));
            appendSwimmingFish(em, fx, by + static_cast<float>((i * 53) % 130), 26.f + static_cast<float>((i * 11) % 16), (i % 2 == 0), i % 2, ga, fx - 380.f, layer);
        }
        counts.fish = cnt;
    }

    auto hasNb = [&](const SolidInfo& cur, float lx, float ly) {
        float rad = cur.rot * kDegToRad, c = std::cos(rad), sn = std::sin(rad);
        float tx = cur.x + (lx * cur.sx) * c + (ly * cur.sy) * sn;
        float ty = cur.y - (lx * cur.sx) * sn + (ly * cur.sy) * c;
        float tol = 8.f * std::max(cur.sx, cur.sy);
        int cx = static_cast<int>(std::floor(tx / 30.f)), cy = static_cast<int>(std::floor(ty / 30.f));
        int rc = std::clamp(static_cast<int>(std::ceil(std::max(cur.sx, cur.sy) * 1.1f)), 1, 2);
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
        float x0 = hL ? -15.45f : -15.f, x1 = hR ? 15.45f : 15.f;
        float y0 = hB ? -15.45f : -15.f, y1 = hT ? 15.45f : 15.f;
        int gx = static_cast<int>(std::round(b.x / (30.f * b.sx))), gy = static_cast<int>(std::round(b.y / (30.f * b.sy)));
        bool chk = ((gx + gy) & 1) == 0;
        ObjTransform btr{b.x, b.y, b.rot, false, false};

        if (g_cfg.extrude3D)
            em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, x0, x1, y0, y1, 1, 5, 5, layer, 5.f, -5.f));

        float bw = (x1 - x0) * b.sx, bh = (y1 - y0) * b.sy;
        if (!hT) appendGlowEdge(em, btr, (x0 + x1) * 0.5f * b.sx, 15.f * b.sy, bw, true, layer, g_cfg.detail);
        if (!hB) appendGlowEdge(em, btr, (x0 + x1) * 0.5f * b.sx, -15.f * b.sy, bw, true, layer, g_cfg.detail);
        if (!hL) appendGlowEdge(em, btr, -15.f * b.sx, (y0 + y1) * 0.5f * b.sy, bh, false, layer, g_cfg.detail);
        if (!hR) appendGlowEdge(em, btr, 15.f * b.sx, (y0 + y1) * 0.5f * b.sy, bh, false, layer, g_cfg.detail);

        em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, x0, x1, y0, y1, 3, 10, (pal.hasBlackHole || g_cfg.pattern == DecoPattern::BlackHole) ? 11 : 1, layer));

        if (g_cfg.detail != DetailLevel::Minimal) {
            DecoPattern pat = resolveAutoPattern(gx, gy, hT, hB, pal);
            switch (pat) {
                case DecoPattern::Frame:
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -11.2f, 11.2f, 10.6f, 11.4f, 3, 14, 3, layer));
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -11.2f, 11.2f, -11.4f, -10.6f, 3, 14, 3, layer));
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -11.4f, -10.6f, -11.2f, 11.2f, 3, 14, 3, layer));
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 10.6f, 11.4f, -11.2f, 11.2f, 3, 14, 3, layer));
                    if (g_cfg.detail >= DetailLevel::Full && chk)
                        em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, 5.2f, 3, 15, 4, layer));
                    break;
                case DecoPattern::Bevel:
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -10.f, 10.f, -10.f, 10.f, 3, 12, 2, layer));
                    if (!hT) em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -10.f, 10.f, 8.6f, 10.f, 3, 14, 4, layer));
                    break;
                case DecoPattern::TopBar:
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -11.5f, 11.5f, 6.f, 7.2f, 3, 14, 3, layer));
                    if (g_cfg.detail == DetailLevel::Ultra)
                        em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -9.f, 9.f, 3.2f, 4.f, 3, 14, 2, layer));
                    break;
                case DecoPattern::Shutter:
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -11.5f, 11.5f, 6.5f, 7.5f, 3, 14, 3, layer));
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -11.5f, 11.5f, 1.5f, 2.5f, 3, 14, 3, layer));
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -11.5f, 11.5f, -5.5f, -4.5f, 3, 14, 2, layer));
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -10.8f, -7.8f, -2.2f, 0.8f, 3, 15, 8, layer));
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 7.8f, 10.8f, -2.2f, 0.8f, 3, 15, 8, layer));
                    break;
                case DecoPattern::TPanel:
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -11.5f, 11.5f, 8.2f, 9.2f, 3, 14, 3, layer));
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -0.55f, 0.55f, -11.f, 8.2f, 3, 14, 3, layer));
                    break;
                case DecoPattern::Pin:
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -9.8f, -6.2f, 0.2f, 3.8f, 3, 15, 4, layer));
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -8.8f, -7.2f, 1.2f, 2.8f, 3, 16, 1, layer));
                    emitBeam(em, btr, -6.5f * b.sx, 0.5f * b.sy, 2.5f * b.sx, -7.5f * b.sy, 0.85f, 3, 14, 4, layer);
                    break;
                case DecoPattern::Hatch:
                    for (int k = -1; k <= 1; ++k) {
                        float hx = k * 6.5f;
                        emitBeam(em, btr, (hx - 1.8f) * b.sx, -13.f * b.sy, (hx + 1.8f) * b.sx, -9.2f * b.sy, 0.8f, 3, 16, 4, layer);
                    }
                    break;
                case DecoPattern::FuelRod:
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -0.6f, 0.6f, y0, y1, 3, 14, chk ? 3 : 2, layer));
                    if (g_cfg.detail >= DetailLevel::Full && (gx % 2 == 0))
                        em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -4.6f, -3.6f, y0, y1, 3, 13, 2, layer));
                    break;
                case DecoPattern::Anathema:
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, hL ? -15.4f : -10.5f, hR ? 15.4f : 10.5f, hB ? -15.4f : -10.5f, hT ? 15.4f : 10.5f, 3, 12, 5, layer));
                    if (chk) {
                        em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -5.8f, 5.8f, -5.8f, 5.8f, 3, 13, 11, layer));
                        em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -5.8f, 5.8f, 4.4f, 5.8f, 3, 14, 3, layer));
                        em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -5.8f, 5.8f, -5.8f, -4.4f, 3, 14, 3, layer));
                    }
                    break;
                case DecoPattern::Cosmic:
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, hL ? -15.4f : -11.f, hR ? 15.4f : 11.f, hB ? -15.4f : -11.f, hT ? 15.4f : 11.f, 3, 12, 2, layer));
                    em.push(makeOrientedRect(btr, 0.f, 0.f, 22.f * b.sx, 1.5f * b.sy, 45.f, 3, 13, 3, layer));
                    em.push(makeOrientedRect(btr, 0.f, 0.f, 22.f * b.sx, 1.5f * b.sy, -45.f, 3, 13, 3, layer));
                    em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, chk ? 7.6f : 4.8f, 3, 14, 1, layer));
                    em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, chk ? 3.6f : 2.2f, 3, 15, 17, layer));
                    break;
                case DecoPattern::NeonGrid:
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -0.45f, 0.45f, y0, y1, 3, 13, 3, layer));
                    em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, x0, x1, -0.45f, 0.45f, 3, 13, 3, layer));
                    if (g_cfg.detail >= DetailLevel::Full && chk)
                        em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -3.f, 3.f, -3.f, 3.f, 3, 14, 17, layer));
                    break;
                case DecoPattern::Crystal:
                    em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, 12.f, 3, 12, 2, layer));
                    em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, 7.6f, 3, 13, 3, layer));
                    em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, 3.2f, 3, 14, 17, layer));
                    break;
                case DecoPattern::FishScale:
                    em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, -7.f, -4.f, 8.8f, 3, 12, 3, layer));
                    em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, -7.f, -2.2f, 8.0f, 3, 13, chk ? 1 : 2, layer));
                    em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 7.f, -4.f, 8.8f, 3, 12, 3, layer));
                    em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 7.f, -2.2f, 8.0f, 3, 13, chk ? 1 : 2, layer));
                    em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 5.f, 8.8f, 3, 14, 3, layer));
                    em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 6.8f, 8.0f, 3, 15, chk ? 2 : 1, layer));
                    break;
                case DecoPattern::BlackHole:
                    if (chk) {
                        em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, 10.f, 3, 12, 6, layer));
                        em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, 4.4f, 3, 13, 1, layer));
                        em.push(makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, -6.5f, 6.f, 2.2f, 3, 15, 17, layer));
                    }
                    break;
                default: // Flat
                    if (!hT && !hL) em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -14.f, -5.f, 9.5f, 14.5f, 3, 13, 6, layer));
                    break;
            }
        }

        // Exposed silhouette rims + inner white-hot filament
        if (!hT) {
            em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, x0, x1, 13.4f, 15.f, 3, 18, 3, layer));
            em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, x0, x1, 14.2f, 15.f, 3, 19, 17, layer));
        }
        if (!hB) {
            em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, x0, x1, -15.f, -13.4f, 3, 18, 3, layer));
            em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, x0, x1, -15.f, -14.2f, 3, 19, 4, layer));
        }
        if (!hL) {
            em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.f, -13.4f, y0, y1, 3, 18, 3, layer));
            em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.f, -14.2f, y0, y1, 3, 19, 4, layer));
        }
        if (!hR) {
            em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 13.4f, 15.f, y0, y1, 3, 18, 3, layer));
            em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 14.2f, 15.f, y0, y1, 3, 19, 4, layer));
        }
        // Corner rivets on Ultra
        if (g_cfg.detail == DetailLevel::Ultra) {
            if (!hT && !hL) em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -12.6f, -10.6f, 10.6f, 12.6f, 3, 20, 17, layer));
            if (!hT && !hR) em.push(makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 10.6f, 12.6f, 10.6f, 12.6f, 3, 20, 17, layer));
        }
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
        appendOrbDeco(em, o->getPositionX(), o->getPositionY(), std::abs(o->getScaleX()), g_cfg.detail, ga, layer);
        if (g_cfg.hideOrbs) hideOriginalObject(o);
    }
    for (auto* o : portals) {
        if (em.full()) break;
        appendPortalDeco(em, {o->getPositionX(), o->getPositionY(), o->getRotation(), o->isFlipX(), o->isFlipY()}, getPortalKind(o), std::abs(o->getScaleY()), g_cfg.detail, ga, layer);
        if (g_cfg.hidePortals) hideOriginalObject(o);
    }

    counts.totalObjs = em.count;
    counts.hitLimit = em.hitLimit;
    return em.out;
}

static int clearAllDeco(LevelEditorLayer* editorLayer) {
    if (!editorLayer || !editorLayer->m_objects) return 0;
    std::vector<GameObject*> toRemove;
    for (auto* obj : CCArrayExt<GameObject*>(editorLayer->m_objects)) {
        if (!obj) continue;
        auto gs = obj->getSaveString(editorLayer);
        if (!gs.empty() && hasGroupInSaveStr(gs.c_str(), kDecoGroupTag)) {
            toRemove.push_back(obj);
        } else if (obj->m_isHide) {
            obj->m_isHide = false;
            obj->setOpacity(255);
            obj->setVisible(true);
        }
    }
    for (auto* obj : toRemove) editorLayer->removeObject(obj, true);
    return static_cast<int>(toRemove.size());
}

// =========================================================
// GRAFFITI "V" LOGO BUTTON FOR EDITOR
// =========================================================

static CCNode* makeGraffitiVButton() {
    float w = 36.f, h = 28.f;
    auto root = CCNode::create();
    root->setContentSize({w, h});
    root->setAnchorPoint({0.5f, 0.5f});

    // Dark obsidian badge + metallic violet/pink rim
    auto plate = makeRoundedBox(w, h, {14, 10, 24}, 248, {182, 86, 255}, 255, 1.5f);
    plate->setPosition({w * 0.5f, h * 0.5f});
    root->addChild(plate, 0);

    // Subtle reddish-pink inner glow slash
    root->addChild(makeRotRectNode(w * 0.5f, h * 0.5f - 1.f, 22.f, 6.f, -12.f, {228, 62, 134}, 72), 2);

    // Graffiti "V" black outline strokes
    drawNodeBeam(root, 8.5f, 22.5f, 17.5f, 5.5f, 6.6f, {0, 0, 0}, 3);
    drawNodeBeam(root, 27.5f, 23.0f, 17.5f, 5.5f, 6.2f, {0, 0, 0}, 3);
    // Body strokes (metallic violet left, reddish-pink right)
    drawNodeBeam(root, 8.5f, 22.5f, 17.5f, 5.5f, 4.2f, {178, 86, 255}, 4);
    drawNodeBeam(root, 27.5f, 23.0f, 17.5f, 5.5f, 3.8f, {244, 78, 152}, 4);
    // Sharp white-cyan graffiti highlight edges + tag serif flair
    drawNodeBeam(root, 7.6f, 23.0f, 16.6f, 6.4f, 1.3f, {242, 228, 255}, 5);
    drawNodeBeam(root, 28.0f, 23.2f, 18.8f, 6.4f, 1.1f, {255, 224, 240}, 5);
    drawNodeBeam(root, 5.5f, 21.5f, 10.5f, 23.5f, 2.2f, {204, 132, 255}, 5);
    // Tiny graffiti drip dot
    root->addChild(makeRotRectNode(17.5f, 3.2f, 2.2f, 2.8f, 0.f, {244, 78, 152}, 255), 5);
    return root;
}

// =========================================================
// MAIN STUDIO POPUP (SEPARATED DECO | COLOR | SETTINGS)
// =========================================================

class AutoDecoPopup : public geode::Popup {
protected:
    EditorUI* m_editorUI = nullptr;
    CCNode* m_uiLayer = nullptr;
    CCMenu* m_uiMenu = nullptr;
    CCNode* m_previewCanvas = nullptr;

    bool init(EditorUI* editorUI) {
        if (!Popup::init(472.f, 286.f)) return false;
        m_editorUI = editorUI;
        if (m_bgSprite) m_bgSprite->setColor({15, 13, 24});
        this->setTitle("VOX AUTO DECO v8.0");

        m_uiLayer = CCNode::create();
        m_uiLayer->setContentSize(m_mainLayer->getContentSize());
        m_mainLayer->addChild(m_uiLayer, 5);

        m_uiMenu = CCMenu::create();
        m_uiMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(m_uiMenu, 10);

        m_previewCanvas = CCNode::create();
        m_previewCanvas->setContentSize({128.f, 146.f});
        m_previewCanvas->setPosition({326.f, 70.f});
        m_mainLayer->addChild(m_previewCanvas, 6);

        this->rebuildAll();
        return true;
    }

    CCMenuItemSpriteExtra* addPill(float cx, float cy, float w, float h, const char* txt, ccColor3B bg, ccColor3B border, ccColor3B textCol, float scale, SEL_MenuHandler cb, int tag = 0, bool bold = true) {
        auto box = makeRoundedBox(w, h, bg, 245, border, 245, 1.3f);
        auto lbl = makeText(txt, scale, textCol, bold);
        lbl->setPosition({w * 0.5f, h * 0.5f + 0.5f});
        box->addChild(lbl, 3);
        auto btn = CCMenuItemSpriteExtra::create(box, this, cb);
        btn->setTag(tag);
        btn->setPosition({cx, cy});
        m_uiMenu->addChild(btn);
        return btn;
    }

    void rebuildAll() {
        m_uiLayer->removeAllChildren();
        m_uiMenu->removeAllChildren();

        const auto& L = kLoc[static_cast<int>(g_cfg.lang)];
        ColorPalette pal = getActivePalette();

        // Top accent bar + Language quick button
        m_uiLayer->addChild(makeRectNode(14.f, 248.f, 444.f, 1.6f, pal.trim, 230), 1);
        addPill(434.f, 263.f, 40.f, 18.f, kLangCodes[static_cast<int>(g_cfg.lang)], {34,26,52}, pal.accent, {245,240,255}, 0.28f, menu_selector(AutoDecoPopup::onCycleLang));

        // 3 Tab Buttons: DECO | COLOR | SETTINGS
        auto makeTab = [&](int idx, float cx, const char* lbl) {
            bool act = (static_cast<int>(g_cfg.tab) == idx);
            addPill(cx, 231.f, 94.f, 21.f, lbl,
                act ? blendColor({26,20,42}, pal.trim, 0.42f) : ccColor3B{24,20,34},
                act ? pal.accent : ccColor3B{64,56,88},
                act ? ccColor3B{255,250,255} : ccColor3B{168,162,188},
                0.26f, menu_selector(AutoDecoPopup::onSwitchTab), idx);
        };
        makeTab(0, 62.f, L.tabDeco);
        makeTab(1, 162.f, L.tabColor);
        makeTab(2, 262.f, L.tabSet);

        // Tab Panel Container
        auto leftBox = makeRoundedBox(298.f, 166.f, {20,17,30}, 240, {58,50,82}, 220, 1.2f);
        leftBox->setPosition({162.f, 132.f});
        m_uiLayer->addChild(leftBox, 0);

        if (g_cfg.tab == StudioTab::Deco) buildDecoTab(pal);
        else if (g_cfg.tab == StudioTab::Color) buildColorTab(pal);
        else buildSettingsTab(pal, L);

        // Right Preview Frame
        auto pvBox = makeRoundedBox(136.f, 192.f, {14,12,24}, 250, pal.trim, 200, 1.3f);
        pvBox->setPosition({390.f, 145.f});
        m_uiLayer->addChild(pvBox, 0);

        auto pvTitle = makeText("PREVIEW", 0.24f, {204,196,228}, true);
        pvTitle->setPosition({390.f, 228.f});
        m_uiLayer->addChild(pvTitle, 2);

        std::string info = fmt::format("{} | {}", kPatternNames[static_cast<int>(g_cfg.pattern)], g_cfg.hasCustomColor ? "RGB" : pal.name);
        auto pvSub = makeText(info.c_str(), 0.42f, pal.accent, false);
        pvSub->setPosition({390.f, 59.f});
        m_uiLayer->addChild(pvSub, 2);

        // Bottom action bar
        addPill(58.f, 22.f, 88.f, 25.f, L.clear, {78,24,38}, {238,78,108}, {255,236,240}, 0.25f, menu_selector(AutoDecoPopup::onClearDeco));
        addPill(162.f, 22.f, 96.f, 25.f, g_cfg.bgEnabled ? L.bgOn : L.bgOff,
            g_cfg.bgEnabled ? ccColor3B{26,76,68} : ccColor3B{38,34,48},
            g_cfg.bgEnabled ? ccColor3B{86,232,196} : ccColor3B{88,80,108},
            {245,250,255}, 0.24f, menu_selector(AutoDecoPopup::onToggleBG));
        addPill(328.f, 22.f, 212.f, 25.f, L.decorate, blendColor(pal.trim, {24,18,38}, 0.25f), pal.accent, {255,252,255}, 0.29f, menu_selector(AutoDecoPopup::onApplyDeco));

        renderPreview(pal);
    }

    void buildDecoTab(const ColorPalette& pal) {
        // 16 Deco patterns (4x4 grid)
        for (int i = 0; i < 16; ++i) {
            bool act = (static_cast<int>(g_cfg.pattern) == i);
            float x = 52.5f + (i % 4) * 73.f;
            float y = 196.f - (i / 4) * 28.f;
            addPill(x, y, 68.f, 23.f, kPatternNames[i],
                act ? blendColor({28,22,42}, pal.trim, 0.45f) : ccColor3B{30,26,44},
                act ? pal.accent : ccColor3B{64,56,88},
                act ? ccColor3B{255,250,255} : ccColor3B{214,208,232},
                0.20f, menu_selector(AutoDecoPopup::onPickPattern), i);
        }

        // Quick target toggles row (Blocks, Slopes, Spikes, Saws, Orbs, Portals, 3D, FX)
        struct QT { const char* lbl; bool on; int id; };
        const QT qts[8] = {
            {"BLK", g_cfg.doBlocks, 0}, {"SLP", g_cfg.doSlopes, 1},
            {"SPK", g_cfg.doSpikes, 2}, {"SAW", g_cfg.doSaws, 3},
            {"ORB", g_cfg.doOrbs, 4},   {"PRT", g_cfg.doPortals, 5},
            {"3D",  g_cfg.extrude3D, 6},{"FX",  g_cfg.spawnFX, 7}
        };
        for (int i = 0; i < 8; ++i) {
            float x = 34.f + i * 36.5f;
            addPill(x, 73.f, 33.f, 21.f, qts[i].lbl,
                qts[i].on ? ccColor3B{54,36,88} : ccColor3B{30,26,40},
                qts[i].on ? pal.accent : ccColor3B{68,62,86},
                qts[i].on ? ccColor3B{248,242,255} : ccColor3B{138,132,156},
                0.19f, menu_selector(AutoDecoPopup::onQuickToggle), qts[i].id);
        }
    }

    void buildColorTab(const ColorPalette& pal) {
        // 32 Palettes (8x4 compact swatch cards)
        for (int i = 0; i < 32; ++i) {
            bool act = (!g_cfg.hasCustomColor && g_cfg.paletteIdx == i);
            float w = 33.5f, h = 23.f;
            float cx = 34.f + (i % 8) * 36.5f;
            float cy = 197.f - (i / 8) * 26.5f;
            auto card = makeRoundedBox(w, h, {26,22,38}, 250, act ? pal.accent : ccColor3B{56,50,76}, act ? 255 : 190, 1.1f);
            card->addChild(makeRectNode(2.5f, 10.f, 9.5f, 10.f, kPalettes[i].bg), 2);
            card->addChild(makeRectNode(12.f, 10.f, 9.5f, 10.f, kPalettes[i].block), 2);
            card->addChild(makeRectNode(21.5f, 10.f, 9.5f, 10.f, kPalettes[i].trim), 2);
            auto nm = makeText(kPalettes[i].name, 0.25f, {236,232,248}, false);
            nm->setPosition({w * 0.5f, 5.f});
            card->addChild(nm, 3);
            auto btn = CCMenuItemSpriteExtra::create(card, this, menu_selector(AutoDecoPopup::onPickPalette));
            btn->setTag(i);
            btn->setPosition({cx, cy});
            m_uiMenu->addChild(btn);
        }

        // Custom RGB bar at bottom of Color tab
        ccColor3B c = g_cfg.hasCustomColor ? g_cfg.customColor : pal.trim;
        m_uiLayer->addChild(makeRectNode(22.f, 56.f, 24.f, 24.f, c, 255), 2);
        auto addRGB = [&](int ch, float x, const char* nm, int val) {
            auto lb = makeText(fmt::format("{}:{}", nm, val).c_str(), 0.34f, {235,232,248}, false);
            lb->setPosition({x, 75.f});
            m_uiLayer->addChild(lb, 2);
            addPill(x - 13.f, 61.f, 22.f, 14.f, "-", {36,30,50}, {90,82,118}, {245,245,255}, 0.24f, menu_selector(AutoDecoPopup::onStepRGB), ch * 2);
            addPill(x + 13.f, 61.f, 22.f, 14.f, "+", {52,36,84}, pal.accent, {245,245,255}, 0.24f, menu_selector(AutoDecoPopup::onStepRGB), ch * 2 + 1);
        };
        addRGB(0, 82.f, "R", c.r);
        addRGB(1, 146.f, "G", c.g);
        addRGB(2, 210.f, "B", c.b);
        addPill(276.f, 67.f, 52.f, 22.f, kLoc[static_cast<int>(g_cfg.lang)].reset, {68,28,38}, {218,78,108}, {255,236,240}, 0.20f, menu_selector(AutoDecoPopup::onResetRGB));
    }

    void buildSettingsTab(const ColorPalette& pal, const LocStrings& L) {
        // Object limit row
        auto limLbl = makeText(L.objLimit, 0.36f, {220,214,240}, false);
        limLbl->setAnchorPoint({0.f, 0.5f});
        limLbl->setPosition({24.f, 198.f});
        m_uiLayer->addChild(limLbl, 2);

        std::string limVal = (g_cfg.objectLimit <= 0) ? std::string(L.unlimited) : fmt::format("{}", g_cfg.objectLimit);
        addPill(148.f, 198.f, 24.f, 19.f, "-", {36,30,50}, {88,80,114}, {245,245,255}, 0.26f, menu_selector(AutoDecoPopup::onStepLimit), -1);
        addPill(206.f, 198.f, 84.f, 19.f, limVal.c_str(), {42,32,66}, pal.accent, {255,250,255}, 0.21f, menu_selector(AutoDecoPopup::onCycleLimitPreset));
        addPill(264.f, 198.f, 24.f, 19.f, "+", {52,36,84}, pal.accent, {245,245,255}, 0.26f, menu_selector(AutoDecoPopup::onStepLimit), 1);

        // Detail | BG Style | Layer | Language
        auto row = [&](float y, const char* key, const char* val, SEL_MenuHandler cb) {
            auto k = makeText(key, 0.36f, {220,214,240}, false);
            k->setAnchorPoint({0.f, 0.5f});
            k->setPosition({24.f, y});
            m_uiLayer->addChild(k, 2);
            addPill(206.f, y, 138.f, 19.f, val, {40,32,62}, pal.trim, {248,244,255}, 0.21f, cb);
        };
        row(172.f, L.detail, kDetailNames[static_cast<int>(g_cfg.detail)], menu_selector(AutoDecoPopup::onCycleDetail));
        row(146.f, L.bgStyle, kBgNames[static_cast<int>(g_cfg.bgStyle)], menu_selector(AutoDecoPopup::onCycleBg));
        row(120.f, L.layer, fmt::format("L{}", g_cfg.layer).c_str(), menu_selector(AutoDecoPopup::onCycleLayer));
        row(94.f,  L.langLabel, kLangCodes[static_cast<int>(g_cfg.lang)], menu_selector(AutoDecoPopup::onCycleLang));

        // Hide original toggles row
        struct HT { const char* lbl; bool on; int id; };
        const HT hts[5] = {
            {"H.BLK", g_cfg.hideBlocks, 0}, {"H.SLP", g_cfg.hideSlopes, 1},
            {"H.HAZ", g_cfg.hideHazards, 2}, {"H.ORB", g_cfg.hideOrbs, 3},
            {"H.PRT", g_cfg.hidePortals, 4}
        };
        for (int i = 0; i < 5; ++i) {
            float x = 48.f + i * 57.f;
            addPill(x, 66.f, 52.f, 19.f, hts[i].lbl,
                hts[i].on ? ccColor3B{36,68,96} : ccColor3B{32,28,44},
                hts[i].on ? ccColor3B{118,212,255} : ccColor3B{68,62,88},
                {245,248,255}, 0.19f, menu_selector(AutoDecoPopup::onHideToggle), hts[i].id);
        }
    }

    void renderPreview(const ColorPalette& pal) {
        m_previewCanvas->removeAllChildren();
        const float W = 128.f, H = 146.f;
        for (int i = 0; i < 5; ++i)
            m_previewCanvas->addChild(makeRectNode(0.f, i * (H / 5.f), W, H / 5.f + 1.f, blendColor(pal.bg, pal.bgTop, i / 4.f)), 0);

        if (pal.hasBlackHole || g_cfg.pattern == DecoPattern::BlackHole) {
            m_previewCanvas->addChild(makeRotRectNode(64.f, 102.f, 62.f, 10.f, -8.f, pal.trim, 120), 1);
            m_previewCanvas->addChild(makeRotRectNode(64.f, 102.f, 54.f, 3.5f, -8.f, pal.accent, 235), 2);
            for (int i = 0; i < 6; ++i) m_previewCanvas->addChild(makeRotRectNode(64.f, 102.f, 26.f, 13.f, i * 30.f, pal.trim, 175), 1);
            for (int i = 0; i < 6; ++i) m_previewCanvas->addChild(makeRotRectNode(64.f, 102.f, 21.f, 10.5f, i * 30.f, {0,0,0}, 255), 3);
        } else if (pal.isAquatic || g_cfg.pattern == DecoPattern::FishScale) {
            m_previewCanvas->addChild(makeRotRectNode(38.f, 92.f, 18.f, 120.f, 14.f, pal.alt2, 34), 1);
            m_previewCanvas->addChild(makeRotRectNode(62.f, 102.f, 20.f, 11.f, 0.f, pal.alt1, 235), 2);
            m_previewCanvas->addChild(makeRotRectNode(48.f, 102.f, 8.f, 8.f, 25.f, pal.alt2, 235), 2);
        } else {
            m_previewCanvas->addChild(makeRotRectNode(24.f, 114.f, 4.f, 4.f, 45.f, pal.accent, 210), 1);
            m_previewCanvas->addChild(makeRotRectNode(98.f, 122.f, 3.f, 3.f, 45.f, pal.alt2, 190), 1);
        }

        // Ground
        m_previewCanvas->addChild(makeRectNode(0.f, 0.f, W, 16.f, pal.ground1), 2);
        m_previewCanvas->addChild(makeRectNode(0.f, 16.f, W, 1.8f, pal.line), 3);

        // Mini Block + Slope + Spike + Saw + Orb + Portal diorama
        m_previewCanvas->addChild(makeRectNode(10.f, 17.8f, 24.f, 24.f, pal.block), 3);
        m_previewCanvas->addChild(makeRectNode(10.f, 40.f, 24.f, 1.8f, pal.trim), 4);
        m_previewCanvas->addChild(makeRectNode(10.f, 40.8f, 24.f, 0.9f, pal.accent), 5);
        m_previewCanvas->addChild(makeRectNode(10.f, 17.8f, 1.6f, 24.f, pal.trim), 4);
        m_previewCanvas->addChild(makeRectNode(32.4f, 17.8f, 1.6f, 24.f, pal.trim), 4);

        // Spike
        drawNodeBeam(m_previewCanvas, 40.f, 18.f, 52.f, 40.f, 1.6f, pal.trim, 4);
        drawNodeBeam(m_previewCanvas, 64.f, 18.f, 52.f, 40.f, 1.6f, pal.trim, 4);
        drawNodeBeam(m_previewCanvas, 40.f, 18.f, 64.f, 18.f, 1.6f, pal.trim, 4);
        drawNodeBeam(m_previewCanvas, 46.f, 21.f, 52.f, 32.f, 1.0f, pal.accent, 5);
        drawNodeBeam(m_previewCanvas, 58.f, 21.f, 52.f, 32.f, 1.0f, pal.accent, 5);

        // Saw
        if (g_cfg.doSaws) {
            for (int k = 0; k < 3; ++k) m_previewCanvas->addChild(makeRotRectNode(86.f, 36.f, 18.f, 18.f, k * 30.f, pal.trim, 220), 4);
            m_previewCanvas->addChild(makeRotRectNode(86.f, 36.f, 10.f, 10.f, 45.f, {0,0,0}, 255), 5);
        }

        // Orb
        if (g_cfg.doOrbs) {
            for (int k = 0; k < 8; ++k) {
                float a = k * 45.f * kDegToRad;
                m_previewCanvas->addChild(makeRotRectNode(24.f + std::cos(a) * 11.f, 66.f + std::sin(a) * 11.f, 5.f, 1.4f, -(k * 45.f + 90.f), pal.accent), 5);
            }
        }

        // Portal
        if (g_cfg.doPortals) {
            m_previewCanvas->addChild(makeRectNode(102.f, 22.f, 2.0f, 52.f, pal.trim), 4);
            m_previewCanvas->addChild(makeRectNode(118.f, 22.f, 2.0f, 52.f, pal.trim), 4);
            m_previewCanvas->addChild(makeRectNode(99.f, 72.f, 24.f, 2.4f, pal.accent), 5);
            m_previewCanvas->addChild(makeRectNode(99.f, 22.f, 24.f, 2.4f, pal.accent), 5);
        }
    }

    void onSwitchTab(CCObject* s) { g_cfg.tab = static_cast<StudioTab>(std::clamp(s->getTag(), 0, 2)); rebuildAll(); }
    void onPickPattern(CCObject* s) { g_cfg.pattern = static_cast<DecoPattern>(std::clamp(s->getTag(), 0, 15)); rebuildAll(); }
    void onPickPalette(CCObject* s) { g_cfg.paletteIdx = std::clamp(s->getTag(), 0, 31); g_cfg.hasCustomColor = false; rebuildAll(); }
    void onCycleLang(CCObject*) { g_cfg.lang = static_cast<Lang>((static_cast<int>(g_cfg.lang) + 1) % 4); rebuildAll(); }
    void onCycleDetail(CCObject*) { g_cfg.detail = static_cast<DetailLevel>((static_cast<int>(g_cfg.detail) + 1) % 4); rebuildAll(); }
    void onCycleBg(CCObject*) { g_cfg.bgStyle = static_cast<BgStyle>((static_cast<int>(g_cfg.bgStyle) + 1) % 7); rebuildAll(); }
    void onCycleLayer(CCObject*) { g_cfg.layer = (g_cfg.layer >= 10) ? 1 : g_cfg.layer + 1; rebuildAll(); }
    void onToggleBG(CCObject*) { g_cfg.bgEnabled = !g_cfg.bgEnabled; rebuildAll(); }
    void onResetRGB(CCObject*) { g_cfg.hasCustomColor = false; rebuildAll(); }

    void onStepLimit(CCObject* s) {
        int d = s->getTag() * 500;
        g_cfg.objectLimit = std::clamp(g_cfg.objectLimit + d, 0, 20000);
        rebuildAll();
    }
    void onCycleLimitPreset(CCObject*) {
        const int p[6] = {1000, 2000, 4000, 8000, 16000, 0};
        int nxt = 0;
        for (int i = 0; i < 6; ++i) if (g_cfg.objectLimit == p[i]) { nxt = (i + 1) % 6; break; }
        g_cfg.objectLimit = p[nxt];
        rebuildAll();
    }
    void onStepRGB(CCObject* s) {
        if (!g_cfg.hasCustomColor) g_cfg.customColor = getActivePalette().trim;
        g_cfg.hasCustomColor = true;
        int ch = s->getTag() / 2, d = (s->getTag() % 2 == 0) ? -24 : 24;
        auto adj = [&](GLubyte& v) { v = static_cast<GLubyte>(std::clamp(static_cast<int>(v) + d, 0, 255)); };
        if (ch == 0) adj(g_cfg.customColor.r);
        else if (ch == 1) adj(g_cfg.customColor.g);
        else adj(g_cfg.customColor.b);
        rebuildAll();
    }
    void onQuickToggle(CCObject* s) {
        switch (s->getTag()) {
            case 0: g_cfg.doBlocks = !g_cfg.doBlocks; break;
            case 1: g_cfg.doSlopes = !g_cfg.doSlopes; break;
            case 2: g_cfg.doSpikes = !g_cfg.doSpikes; break;
            case 3: g_cfg.doSaws = !g_cfg.doSaws; break;
            case 4: g_cfg.doOrbs = !g_cfg.doOrbs; break;
            case 5: g_cfg.doPortals = !g_cfg.doPortals; break;
            case 6: g_cfg.extrude3D = !g_cfg.extrude3D; break;
            case 7: g_cfg.spawnFX = !g_cfg.spawnFX; break;
        }
        rebuildAll();
    }
    void onHideToggle(CCObject* s) {
        switch (s->getTag()) {
            case 0: g_cfg.hideBlocks = !g_cfg.hideBlocks; break;
            case 1: g_cfg.hideSlopes = !g_cfg.hideSlopes; break;
            case 2: g_cfg.hideHazards = !g_cfg.hideHazards; break;
            case 3: g_cfg.hideOrbs = !g_cfg.hideOrbs; break;
            case 4: g_cfg.hidePortals = !g_cfg.hidePortals; break;
        }
        rebuildAll();
    }
    void onClearDeco(CCObject*) {
        if (!m_editorUI || !m_editorUI->m_editorLayer) return;
        int n = clearAllDeco(m_editorUI->m_editorLayer);
        Notification::create(fmt::format("{}: {}", kLoc[static_cast<int>(g_cfg.lang)].cleared, n), n > 0 ? NotificationIcon::Success : NotificationIcon::Info)->show();
    }
    void onApplyDeco(CCObject*) {
        if (!m_editorUI || !m_editorUI->m_editorLayer) return;
        const auto& L = kLoc[static_cast<int>(g_cfg.lang)];
        auto sel = m_editorUI->getSelectedObjects();
        if (!sel || sel->count() == 0) {
            FLAlertLayer::create("Vox Auto Deco", L.needSel, "OK")->show();
            return;
        }
        DecoCounts c;
        std::string str = buildAutoDecoString(sel, m_editorUI->m_editorLayer, c);
        if (str.empty()) {
            FLAlertLayer::create("Vox Auto Deco", L.noMatch, "OK")->show();
            return;
        }
        m_editorUI->deselectAll();
        m_editorUI->pasteObjects(str, false, false);
        std::string msg = fmt::format("{} obj ({}b {}s {}sp {}sw {}o {}p)", c.totalObjs, c.blocks, c.slopes, c.spikes, c.saws, c.orbs, c.portals);
        if (c.hitLimit) msg += std::string(" | ") + L.limitHit;
        Notification::create(msg, c.hitLimit ? NotificationIcon::Warning : NotificationIcon::Success)->show();
        this->onClose(nullptr);
    }

public:
    static AutoDecoPopup* create(EditorUI* editorUI) {
        auto ret = new AutoDecoPopup();
        if (ret && ret->init(editorUI)) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(VoxEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        if (auto menu = this->getChildByID("editor-buttons-menu")) {
            auto btn = CCMenuItemSpriteExtra::create(
                makeGraffitiVButton(), this, menu_selector(VoxEditorUI::onOpenAutoDeco)
            );
            btn->setID("vox-auto-deco-btn"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onOpenAutoDeco(CCObject*) { AutoDecoPopup::create(this)->show(); }
};
