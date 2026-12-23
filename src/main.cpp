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

enum class DecoPattern : int {
    Lineless = 0,
    BevelCap = 1,
    Layer3D = 2,
    Stripe = 3,
    Tech = 4,
    Shadow = 5,
    BlackHole = 6,
    Anathema = 7,
    Cosmic = 8,
    Neon = 9,
    Fish = 10,
    Reef = 11
};

struct DecoTheme {
    const char* shortName;
    const char* fullName;
    bool isDark;
    bool isAquatic;
    ccColor3B bgTop;    // Atas langit / permukaan air (Ch 16)
    ccColor3B bg;       // Horizon / dasar (Ch 1000)
    ccColor3B ground1;  // Ground utama (Ch 1001)
    ccColor3B ground2;  // Ground bawah (Ch 1009)
    ccColor3B line;     // Garis ground (Ch 1002)
    ccColor3B block;    // Ch 1: Base block
    ccColor3B inner;    // Ch 2: Panel dalam / variasi
    ccColor3B trim;     // Ch 3: Outline / bevel / ring
    ccColor3B accent;   // Ch 4: Highlight / inti cerah
    ccColor3B shadow;   // Ch 5: Drop shadow / AO gelap
    ccColor3B fishMain; // Ch 8: Warna utama ikan
    ccColor3B fishAlt;  // Ch 9: Warna belang/sirip/gelembung
};

static const std::array<DecoTheme, 16> kThemes = {{
    {"Sky", "Sky Flat", false, false,
        {56, 134, 168}, {86, 166, 194}, {26, 108, 194}, {22, 68, 165}, {22, 68, 165},
        {26, 108, 194}, {20, 84, 158}, {64, 152, 228}, {148, 224, 255}, {14, 54, 120},
        {255, 138, 102}, {242, 250, 255}},
    {"Mint", "Ice Mint", false, false,
        {54, 146, 144}, {94, 188, 180}, {30, 111, 120}, {21, 82, 92}, {21, 82, 92},
        {35, 133, 138}, {26, 104, 110}, {88, 200, 196}, {192, 250, 242}, {16, 66, 74},
        {255, 166, 108}, {240, 255, 252}},
    {"Void", "Void Violet", true, false,
        {10, 6, 20}, {30, 16, 56}, {18, 10, 33}, {10, 5, 18}, {88, 48, 148},
        {38, 20, 66}, {24, 12, 46}, {122, 74, 202}, {208, 166, 255}, {10, 4, 20},
        {188, 118, 255}, {242, 228, 255}},
    {"Coral", "Sunset Coral", false, false,
        {178, 88, 96}, {228, 142, 118}, {122, 50, 72}, {84, 30, 50}, {84, 30, 50},
        {156, 65, 84}, {124, 46, 64}, {244, 144, 124}, {255, 218, 194}, {72, 24, 40},
        {255, 212, 92}, {255, 246, 238}},
    {"Rose", "Rose Noir", true, false,
        {24, 10, 18}, {68, 28, 48}, {36, 16, 28}, {22, 8, 17}, {152, 54, 92},
        {86, 30, 58}, {58, 18, 38}, {212, 82, 128}, {255, 162, 194}, {24, 8, 18},
        {255, 118, 162}, {255, 236, 244}},
    {"Cosmic", "Cosmic Indigo", true, false,
        {8, 12, 30}, {26, 38, 84}, {13, 19, 42}, {7, 10, 24}, {62, 108, 214},
        {28, 44, 90}, {18, 28, 62}, {78, 130, 244}, {126, 238, 255}, {8, 12, 30},
        {82, 220, 255}, {228, 248, 255}},
    {"Crimsn", "Anathema Dark", true, false,
        {12, 6, 9}, {36, 16, 22}, {18, 10, 14}, {9, 4, 6}, {138, 26, 48},
        {42, 20, 28}, {26, 12, 18}, {168, 34, 60}, {242, 88, 112}, {10, 4, 7},
        {235, 62, 92}, {255, 224, 228}},
    {"Slate", "Clean Slate", true, false,
        {28, 34, 44}, {62, 72, 90}, {36, 43, 55}, {24, 30, 38}, {96, 112, 138},
        {44, 52, 68}, {32, 38, 50}, {116, 132, 160}, {220, 232, 248}, {18, 22, 30},
        {168, 198, 238}, {240, 246, 255}},
    {"BHole", "Singularity", true, false,
        {4, 3, 10}, {16, 10, 32}, {8, 6, 16}, {3, 2, 8}, {118, 82, 208},
        {14, 10, 22}, {8, 6, 14}, {148, 104, 246}, {240, 234, 255}, {3, 2, 8},
        {168, 122, 255}, {245, 238, 255}},
    {"Cyber", "Cyber Cyan", true, false,
        {6, 16, 22}, {14, 46, 56}, {10, 26, 34}, {5, 14, 20}, {36, 186, 204},
        {16, 44, 54}, {10, 28, 36}, {46, 212, 222}, {184, 255, 255}, {6, 18, 24},
        {54, 240, 244}, {226, 255, 255}},
    {"Gold", "Obsidian Gold", true, false,
        {12, 10, 10}, {38, 28, 20}, {20, 16, 14}, {10, 8, 8}, {186, 134, 54},
        {30, 24, 20}, {20, 16, 14}, {214, 158, 66}, {255, 228, 150}, {10, 8, 8},
        {255, 198, 72}, {255, 246, 214}},
    {"Sakura", "Sakura Dusk", false, false,
        {118, 72, 112}, {214, 136, 162}, {92, 46, 78}, {64, 28, 56}, {184, 96, 134},
        {128, 62, 96}, {98, 44, 74}, {238, 138, 174}, {255, 220, 234}, {54, 24, 46},
        {255, 128, 166}, {255, 244, 248}},
    {"Koi", "Koi Pond", true, true,
        {16, 62, 74}, {8, 34, 44}, {12, 40, 48}, {6, 22, 28}, {238, 128, 78},
        {222, 82, 42}, {178, 56, 28}, {252, 152, 84}, {252, 244, 226}, {96, 26, 14},
        {245, 92, 44}, {252, 246, 236}},
    {"Clown", "Clownfish Reef", false, true,
        {46, 158, 206}, {18, 88, 138}, {20, 74, 118}, {12, 48, 84}, {255, 156, 76},
        {242, 108, 34}, {198, 76, 18}, {255, 158, 72}, {252, 250, 244}, {124, 44, 12},
        {255, 116, 28}, {255, 252, 246}},
    {"Betta", "Betta Violet", true, true,
        {22, 14, 52}, {8, 6, 24}, {14, 10, 32}, {7, 5, 18}, {178, 84, 212},
        {66, 28, 108}, {40, 16, 72}, {176, 72, 204}, {126, 238, 255}, {20, 8, 38},
        {218, 74, 212}, {118, 242, 255}},
    {"Abyss", "Abyssal Fish", true, true,
        {10, 44, 72}, {4, 14, 28}, {6, 20, 38}, {3, 10, 20}, {46, 218, 224},
        {16, 46, 74}, {10, 30, 52}, {42, 178, 202}, {152, 255, 248}, {6, 16, 30},
        {62, 246, 236}, {212, 255, 252}}
}};

static const std::array<const char*, 12> kPatternShort = {{
    "Lineless", "Bevel", "Layer3D", "Stripe",
    "Tech", "Shadow", "B.Hole", "Anathema",
    "Cosmic", "Neon", "Fish", "Reef"
}};

static const std::array<const char*, 12> kPatternFull = {{
    "Lineless Flat", "Bevel Top Trim", "Layered 3D Panel", "Clean Stripe",
    "Tech Perimeter", "Floating Shadow", "Blackhole Deco", "Anathema Window",
    "Cosmic Cyclone", "Clean Void Rim", "Fish Scale Deco", "Coral & Bubble"
}};

static ccColor3B blendColor(ccColor3B a, ccColor3B b, float t) {
    t = std::clamp(t, 0.f, 1.f);
    return {
        static_cast<GLubyte>(std::clamp(a.r + (b.r - a.r) * t, 0.f, 255.f)),
        static_cast<GLubyte>(std::clamp(a.g + (b.g - a.g) * t, 0.f, 255.f)),
        static_cast<GLubyte>(std::clamp(a.b + (b.b - a.b) * t, 0.f, 255.f))
    };
}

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

static std::string makeColorTrigger(float x, float y, int ch, ccColor3B col, bool blending, float opacity = 1.f) {
    return fmt::format(
        "1,899,2,{:.0f},3,{:.0f},7,{},8,{},9,{},10,0,17,{},20,1,23,{},35,{:.2f},57,99;",
        x, y, static_cast<int>(col.r), static_cast<int>(col.g), static_cast<int>(col.b),
        blending ? 1 : 0, ch, opacity
    );
}

static std::string makeRotateTrigger(float x, float y, int targetG, int centerG, int times360, float duration) {
    return fmt::format(
        "1,1346,2,{:.1f},3,{:.1f},10,{:.1f},20,1,30,0,51,{},68,0,69,{},70,0,71,{},57,99;",
        x, y, duration, targetG, times360, centerG
    );
}

static std::string makeMoveTrigger(float x, float y, int targetG, float dx, float dy, float duration, int easing = 1) {
    return fmt::format(
        "1,901,2,{:.1f},3,{:.1f},10,{:.1f},20,1,28,{:.0f},29,{:.0f},30,{},51,{},57,99;",
        x, y, duration, dx, dy, easing, targetG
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
        if (*p == ',') ++p;
        else break;
    }
    return maxG;
}

static int findNextFreeGroupID(LevelEditorLayer* editorLayer) {
    static int s_lastAllocated = 100;
    int maxUsed = std::max(100, s_lastAllocated);
    if (editorLayer && editorLayer->m_objects) {
        int checked = 0;
        for (auto* obj : CCArrayExt<GameObject*>(editorLayer->m_objects)) {
            if (!obj) continue;
            if (++checked > 3500) break;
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
    int alloc() {
        int g = nextG++;
        if (nextG > 9900) nextG = 101;
        return g;
    }
};

struct ObjTransform {
    float cx;
    float cy;
    float rotDeg;
    bool flipX;
    bool flipY;
};

static CCPoint localToWorld(const ObjTransform& tr, float lx, float ly, float worldOffX = 0.f, float worldOffY = 0.f) {
    float fx = tr.flipX ? -lx : lx;
    float fy = tr.flipY ? -ly : ly;
    float rad = tr.rotDeg * kDegToRad;
    float c = std::cos(rad);
    float sn = std::sin(rad);
    return {
        tr.cx + fx * c + fy * sn + worldOffX,
        tr.cy - fx * sn + fy * c + worldOffY
    };
}

static std::string makeOrientedRect(
    const ObjTransform& tr, float lx, float ly, float w, float h, float localRotDeg,
    int zLayer, int zOrder, int colChannel, float worldOffX = 0.f, float worldOffY = 0.f,
    const char* groups = "99"
) {
    if (w <= 0.25f || h <= 0.25f) return "";
    CCPoint wp = localToWorld(tr, lx, ly, worldOffX, worldOffY);
    float r = (tr.flipX != tr.flipY) ? -localRotDeg : localRotDeg;
    return fmt::format(
        "1,211,2,{:.2f},3,{:.2f},6,{:.2f},20,1,21,{},24,{},25,{},128,{:.3f},129,{:.3f},57,{};",
        wp.x, wp.y, tr.rotDeg + r, colChannel, zLayer, zOrder, w / 30.f, h / 30.f, groups
    );
}

static std::string makeRectLocal(
    float cx, float cy, float rotDeg, float sx, float sy,
    float x0, float x1, float y0, float y1,
    int zLayer, int zOrder, int colChannel,
    float worldOffX = 0.f, float worldOffY = 0.f,
    const char* groups = "99"
) {
    float w = (x1 - x0) * sx;
    float h = (y1 - y0) * sy;
    if (w <= 0.2f || h <= 0.2f) return "";
    ObjTransform tr{cx, cy, rotDeg, false, false};
    float lx = (x0 + x1) * 0.5f * sx;
    float ly = (y0 + y1) * 0.5f * sy;
    return makeOrientedRect(tr, lx, ly, w, h, 0.f, zLayer, zOrder, colChannel, worldOffX, worldOffY, groups);
}

static std::string makeWorldRect(
    float cx, float cy, float w, float h, float rotDeg,
    int zLayer, int zOrder, int colChannel, const char* groups = "99"
) {
    if (w <= 0.2f || h <= 0.2f) return "";
    return fmt::format(
        "1,211,2,{:.2f},3,{:.2f},6,{:.2f},20,1,21,{},24,{},25,{},128,{:.3f},129,{:.3f},57,{};",
        cx, cy, rotDeg, colChannel, zLayer, zOrder, w / 30.f, h / 30.f, groups
    );
}

static std::string makeFishPart(
    float cx, float cy, float lx, float ly, float w, float h, float rotDeg,
    bool facingRight, int zOrder, int colChannel, const char* groups
) {
    float d = facingRight ? 1.f : -1.f;
    return makeWorldRect(cx + d * lx, cy + ly, w, h, d * rotDeg, -3, zOrder, colChannel, groups);
}

static std::string makeDiamondLocal(
    float cx, float cy, float rotDeg, float sx, float sy,
    float lx, float ly, float size,
    int zLayer, int zOrder, int colChannel
) {
    float d = size * std::min(sx, sy);
    ObjTransform tr{cx, cy, rotDeg, false, false};
    return makeOrientedRect(tr, lx * sx, ly * sy, d, d, 45.f, zLayer, zOrder, colChannel);
}

static bool isSawObject(GameObject* obj) {
    if (!obj) return false;
    int id = obj->m_objectID;
    if (id == 88 || id == 89 || id == 98) return true;
    if (obj->m_objectType == GameObjectType::AnimatedHazard) return true;
    if (obj->m_objectRadius > 0.f) return true;
    return false;
}

static void hideOriginalObject(GameObject* obj) {
    if (!obj) return;
    obj->m_isHide = true;
    obj->setOpacity(0);
    obj->setVisible(false);
}

static void appendGlowBar(
    std::string& out, const ObjTransform& tr,
    float lx, float ly, float len, float baseThickness, float localRotDeg,
    bool isHorizontal
) {
    float w1 = isHorizontal ? len : baseThickness;
    float h1 = isHorizontal ? baseThickness : len;
    float w2 = isHorizontal ? (len + 4.f) : (baseThickness * 2.2f);
    float h2 = isHorizontal ? (baseThickness * 2.2f) : (len + 4.f);
    out += makeOrientedRect(tr, lx, ly, w2, h2, localRotDeg, 3, 7, 6);
    out += makeOrientedRect(tr, lx, ly, w1, h1, localRotDeg, 3, 8, 7);
}

static void appendSpikeDeco(
    std::string& out, const ObjTransform& tr, float rawW, float rawH,
    DecoPattern pattern, bool drawShadow, bool drawGlow
) {
    float w = rawW + 0.8f;
    float h = rawH + 0.8f;
    float hw = w * 0.5f;
    float hh = h * 0.5f;

    int strips = std::clamp(static_cast<int>(std::ceil(h / 2.0f)), 10, 18);
    float dy = h / static_cast<float>(strips);

    if (drawShadow) {
        int sStrips = std::clamp(strips / 2, 5, 8);
        float sdy = h / static_cast<float>(sStrips);
        for (int i = 0; i < sStrips - 1; ++i) {
            float y0 = -hh + i * sdy;
            float y1 = y0 + sdy;
            float shw = hw * ((hh - y1) / h);
            out += makeOrientedRect(tr, 0.f, (y0 + y1) * 0.5f, shw * 2.f + 0.1f, sdy + 0.35f, 0.f, 1, 5, 5, 4.0f, -4.5f);
        }
    }

    for (int i = 0; i < strips - 1; ++i) {
        float y0 = -hh + i * dy;
        float y1 = y0 + dy;
        float t = static_cast<float>(i) / static_cast<float>(strips);
        float shw = hw * ((hh - y1) / h);
        int col = (pattern == DecoPattern::BlackHole) ? 11 : 1;
        if ((pattern == DecoPattern::Stripe && (i % 3 == 1)) ||
            (pattern == DecoPattern::Cosmic && (i % 4 == 2))) {
            col = 2;
        } else if (pattern == DecoPattern::Fish) {
            if (t >= 0.34f && t <= 0.50f) col = 4;
            else if (t >= 0.28f && t < 0.34f) col = 2;
        } else if (pattern == DecoPattern::Reef && t >= 0.64f) {
            col = 3;
        }
        out += makeOrientedRect(tr, 0.f, (y0 + y1) * 0.5f, shw * 2.f + 0.15f, dy + 0.3f, 0.f, 3, 24, col);
    }

    if (pattern == DecoPattern::Layer3D || pattern == DecoPattern::Tech ||
        pattern == DecoPattern::Anathema || pattern == DecoPattern::Cosmic ||
        pattern == DecoPattern::Reef) {
        int inStrips = 7;
        float ih = h * 0.58f;
        float iw = w * 0.54f;
        float iyBase = -hh + h * 0.1f;
        float idy = ih / static_cast<float>(inStrips);
        for (int i = 0; i < inStrips - 1; ++i) {
            float y0 = iyBase + i * idy;
            float y1 = y0 + idy;
            float shw = (iw * 0.5f) * ((iyBase + ih - y1) / ih);
            out += makeOrientedRect(tr, 0.f, (y0 + y1) * 0.5f, shw * 2.f + 0.1f, idy + 0.3f, 0.f, 3, 25, (pattern == DecoPattern::Anathema) ? 5 : 2);
        }
    }

    float edgeLen = std::sqrt(hw * hw + h * h);
    float ux = hw / edgeLen;
    float uy = h / edgeLen;
    float nx = h / edgeLen;
    float ny = -hw / edgeLen;
    float stepErr = (hw / static_cast<float>(strips)) * nx;

    bool isLineless = (pattern == DecoPattern::Lineless);
    float beamT = isLineless ? std::max(1.35f, stepErr * 1.45f) : std::max(2.1f, stepErr * 1.9f);
    float sBot = beamT * 0.2f;
    float sTop = beamT * 0.55f;
    float useLen = std::max(0.5f, edgeLen - sBot - sTop);
    float tMid = (sBot + (edgeLen - sTop)) * 0.5f;

    float lcx = -hw + ux * tMid + nx * (beamT * 0.5f);
    float lcy = -hh + uy * tMid + ny * (beamT * 0.5f);
    float edgeDeg = std::atan2(hw, h) * kRadToDeg;

    int leftCol = isLineless ? 1 : (
        (pattern == DecoPattern::BevelCap || pattern == DecoPattern::Shadow ||
         pattern == DecoPattern::Neon || pattern == DecoPattern::BlackHole ||
         pattern == DecoPattern::Fish) ? 4 : 3
    );
    int rightCol = isLineless ? 1 : (pattern == DecoPattern::Neon ? 4 : 3);

    if (drawGlow) {
        float gThick = isLineless ? 4.2f : 5.4f;
        out += makeOrientedRect(tr, lcx, lcy, gThick * 1.7f, useLen + 3.f, edgeDeg, 3, 22, 6);
        out += makeOrientedRect(tr, -lcx, lcy, gThick * 1.7f, useLen + 3.f, -edgeDeg, 3, 22, 6);
        out += makeOrientedRect(tr, 0.f, hh - 0.5f, 8.f, 8.f, 45.f, 3, 23, 7);
    }

    out += makeOrientedRect(tr, lcx, lcy, beamT, useLen, edgeDeg, 3, 26, leftCol);
    out += makeOrientedRect(tr, -lcx, lcy, beamT, useLen, -edgeDeg, 3, 26, rightCol);
    out += makeOrientedRect(tr, 0.f, hh - 1.15f, std::min(1.35f, beamT * 0.72f), 2.4f, 0.f, 3, 27, (pattern == DecoPattern::Reef) ? 4 : leftCol);

    if (!isLineless) {
        int baseCol = (pattern == DecoPattern::BevelCap || pattern == DecoPattern::Anathema || pattern == DecoPattern::Fish) ? 5 : 3;
        out += makeOrientedRect(tr, 0.f, -hh + 0.9f, w, 1.8f, 0.f, 3, 26, baseCol);
    }
    if (pattern == DecoPattern::Tech || pattern == DecoPattern::Cosmic) {
        float dSz = std::min(hw, hh) * 0.34f;
        out += makeOrientedRect(tr, 0.f, -hh * 0.42f, dSz, dSz, 45.f, 3, 27, 3);
        out += makeOrientedRect(tr, 0.f, -hh * 0.42f, dSz * 0.5f, dSz * 0.5f, 45.f, 3, 28, 4);
    } else if (pattern == DecoPattern::BlackHole) {
        out += makeOrientedRect(tr, 0.f, -hh * 0.4f, 5.2f, 5.2f, 45.f, 3, 27, 7);
        out += makeOrientedRect(tr, 0.f, -hh * 0.4f, 2.8f, 2.8f, 45.f, 3, 28, 4);
    } else if (pattern == DecoPattern::Layer3D || pattern == DecoPattern::Anathema) {
        out += makeOrientedRect(tr, 0.f, -hh * 0.16f, 1.4f, h * 0.42f, 0.f, 3, 27, (pattern == DecoPattern::Anathema) ? 4 : 3);
    } else if (pattern == DecoPattern::Stripe) {
        out += makeOrientedRect(tr, 0.f, -hh + 3.4f, w * 0.72f, 1.3f, 0.f, 3, 27, 4);
    } else if (pattern == DecoPattern::Reef) {
        out += makeOrientedRect(tr, 0.f, -hh * 0.36f, 4.4f, 4.4f, 45.f, 3, 27, 9);
        out += makeOrientedRect(tr, 0.f, -hh * 0.36f, 2.2f, 2.2f, 45.f, 3, 28, 2);
    }
}

static void appendSlopeDeco(
    std::string& out, const ObjTransform& tr, float rawW, float rawH,
    DecoPattern pattern, bool drawShadow, bool drawGlow
) {
    float w = rawW + 0.7f;
    float h = rawH + 0.7f;
    float hw = w * 0.5f;
    float hh = h * 0.5f;

    int strips = std::clamp(static_cast<int>(std::ceil(h / 2.3f)), 10, 16);
    float dy = h / static_cast<float>(strips);

    if (drawShadow) {
        int sStrips = std::clamp(strips / 2, 5, 8);
        float sdy = h / static_cast<float>(sStrips);
        for (int i = 0; i < sStrips - 1; ++i) {
            float y0 = -hh + i * sdy;
            float y1 = y0 + sdy;
            float xHyp = -hw + w * ((y1 + hh) / h);
            float sw = hw - xHyp;
            out += makeOrientedRect(tr, (xHyp + hw) * 0.5f, (y0 + y1) * 0.5f, sw + 0.2f, sdy + 0.35f, 0.f, 1, 5, 5, 4.0f, -4.5f);
        }
    }

    int fillCol = (pattern == DecoPattern::BlackHole) ? 11 : 1;
    for (int i = 0; i < strips - 1; ++i) {
        float y0 = -hh + i * dy;
        float y1 = y0 + dy;
        float t = static_cast<float>(i) / static_cast<float>(strips);
        float xHyp = -hw + w * ((y1 + hh) / h);
        float sw = hw - xHyp;
        int col = fillCol;
        if ((pattern == DecoPattern::Stripe || pattern == DecoPattern::Cosmic) && (i % 3 == 1)) col = 2;
        else if (pattern == DecoPattern::Fish && t >= 0.42f && t <= 0.58f) col = 4;
        else if (pattern == DecoPattern::Fish && t < 0.22f) col = 2;
        out += makeOrientedRect(tr, (xHyp + hw) * 0.5f, (y0 + y1) * 0.5f, sw + 0.25f, dy + 0.3f, 0.f, 3, 20, col);
    }

    if (pattern == DecoPattern::Layer3D || pattern == DecoPattern::Tech ||
        pattern == DecoPattern::Anathema || pattern == DecoPattern::Cosmic ||
        pattern == DecoPattern::Reef) {
        int inStrips = 7;
        float pad = 4.2f;
        float iw = std::max(4.f, w - pad * 2.2f);
        float ih = std::max(4.f, h - pad * 2.2f);
        float idy = ih / static_cast<float>(inStrips);
        float xRight = hw - pad;
        float yBot = -hh + pad;
        for (int i = 0; i < inStrips - 1; ++i) {
            float y0 = yBot + i * idy;
            float y1 = y0 + idy;
            float xHyp = (xRight - iw) + iw * ((y1 - yBot) / ih);
            float sw = xRight - xHyp;
            out += makeOrientedRect(tr, (xHyp + xRight) * 0.5f, (y0 + y1) * 0.5f, sw + 0.15f, idy + 0.3f, 0.f, 3, 21, (pattern == DecoPattern::Anathema) ? 5 : 2);
        }
    }

    float hypLen = std::sqrt(w * w + h * h);
    float ux = w / hypLen;
    float uy = h / hypLen;
    float nx = h / hypLen;
    float ny = -w / hypLen;
    float stepErr = (w / static_cast<float>(strips)) * nx;

    bool isLineless = (pattern == DecoPattern::Lineless);
    float beamT = isLineless ? std::max(1.8f, stepErr * 1.4f) : std::max(3.8f, stepErr * 1.85f);
    float sStart = std::min(hypLen * 0.18f, beamT * 0.45f * (w / std::max(1.f, h)));
    float sEnd = std::min(hypLen * 0.18f, beamT * 0.45f * (h / std::max(1.f, w)));
    float useLen = std::max(1.f, hypLen - sStart - sEnd);
    float tMid = (sStart + (hypLen - sEnd)) * 0.5f;

    float bcx = -hw + ux * tMid + nx * (beamT * 0.5f);
    float bcy = -hh + uy * tMid + ny * (beamT * 0.5f);
    float hypDeg = -std::atan2(h, w) * kRadToDeg;

    if (drawGlow) {
        out += makeOrientedRect(tr, bcx, bcy, useLen + 3.f, beamT + 5.5f, hypDeg, 3, 18, 6);
        out += makeOrientedRect(tr, bcx, bcy, useLen + 1.f, beamT + 2.2f, hypDeg, 3, 19, 7);
    }

    out += makeOrientedRect(tr, bcx, bcy, useLen, beamT, hypDeg, 3, 22, isLineless ? 1 : 3);

    if (!isLineless) {
        float hiT = 1.6f;
        float hcx = -hw + ux * tMid + nx * (hiT * 0.5f);
        float hcy = -hh + uy * tMid + ny * (hiT * 0.5f);
        out += makeOrientedRect(tr, hcx, hcy, useLen, hiT, hypDeg, 3, 23, 4);

        int botCol = (pattern == DecoPattern::BevelCap || pattern == DecoPattern::Anathema || pattern == DecoPattern::Fish) ? 5 : 3;
        int sideCol = (pattern == DecoPattern::BevelCap) ? 2 : 3;
        out += makeOrientedRect(tr, 0.f, -hh + 1.1f, w, 2.2f, 0.f, 3, 22, botCol);
        out += makeOrientedRect(tr, hw - 1.1f, 0.f, 2.2f, h, 0.f, 3, 22, sideCol);

        if (pattern == DecoPattern::Tech || pattern == DecoPattern::Cosmic) {
            float dSz = std::min(hw, hh) * 0.4f;
            out += makeOrientedRect(tr, hw * 0.36f, -hh * 0.36f, dSz, dSz, 45.f, 3, 24, 3);
            out += makeOrientedRect(tr, hw * 0.36f, -hh * 0.36f, dSz * 0.5f, dSz * 0.5f, 45.f, 3, 25, 4);
        } else if (pattern == DecoPattern::BlackHole) {
            out += makeOrientedRect(tr, hw * 0.42f, -hh * 0.42f, 4.2f, 4.2f, 45.f, 3, 24, 4);
        } else if (pattern == DecoPattern::Stripe) {
            out += makeOrientedRect(tr, hw * 0.46f, -hh + 4.4f, 3.2f, 3.2f, 0.f, 3, 24, 4);
        } else if (pattern == DecoPattern::Fish || pattern == DecoPattern::Reef) {
            out += makeOrientedRect(tr, hw * 0.44f, -hh * 0.38f, 4.4f, 4.4f, 45.f, 3, 24, 9);
            out += makeOrientedRect(tr, hw * 0.44f, -hh * 0.38f, 2.2f, 2.2f, 45.f, 3, 25, 2);
        }
    }
}

static void appendSawDeco(
    std::string& out, const ObjTransform& tr, float radius,
    DecoPattern pattern, bool drawShadow, bool drawGlow,
    GroupAllocator& ga, int sawIdx
) {
    float r = std::max(8.f, radius * 1.03f);
    float outerSq = r * 1.4142f;

    int targetG = ga.alloc();
    int centerG = ga.alloc();
    std::string grp = fmt::format("99.{}", targetG);
    std::string grpPivot = fmt::format("99.{}.{}", targetG, centerG);
    const char* gp = grp.c_str();

    if (drawShadow) {
        for (int i = 0; i < 3; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 30.f, 1, 5, 5, 4.0f, -4.5f, "99");
    }

    if (drawGlow) {
        for (int i = 0; i < 3; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 1.18f, outerSq * 1.18f, i * 30.f, 3, 21, 6, 0.f, 0.f, gp);
        for (int i = 0; i < 2; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 1.08f, outerSq * 1.08f, i * 45.f, 3, 22, 7, 0.f, 0.f, gp);
    }

    if (pattern == DecoPattern::Lineless) {
        for (int i = 0; i < 3; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 30.f, 3, 24, 1, 0.f, 0.f, gp);
    } else if (pattern == DecoPattern::Fish) {
        for (int i = 0; i < 2; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 45.f, 3, 24, 8, 0.f, 0.f, gp);
        for (int i = 0; i < 2; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.84f, outerSq * 0.84f, 22.5f + i * 45.f, 3, 25, 3, 0.f, 0.f, gp);
        for (int i = 0; i < 2; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.62f, outerSq * 0.62f, i * 45.f, 3, 26, 9, 0.f, 0.f, gp);
        out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.36f, outerSq * 0.36f, 0.f, 3, 27, 4, 0.f, 0.f, gp);
    } else if (pattern == DecoPattern::Reef) {
        for (int i = 0; i < 3; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 30.f, 3, 24, 3, 0.f, 0.f, gp);
        for (int i = 0; i < 3; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.80f, outerSq * 0.80f, i * 30.f, 3, 25, 1, 0.f, 0.f, gp);
        for (int i = 0; i < 2; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.48f, outerSq * 0.48f, i * 45.f, 3, 26, 9, 0.f, 0.f, gp);
    } else if (pattern == DecoPattern::BlackHole) {
        for (int i = 0; i < 3; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 30.f, 3, 24, 3, 0.f, 0.f, gp);
        for (int i = 0; i < 3; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.84f, outerSq * 0.84f, i * 30.f + 15.f, 3, 25, 11, 0.f, 0.f, gp);
        for (int i = 0; i < 2; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.56f, outerSq * 0.56f, i * 45.f, 3, 26, 4, 0.f, 0.f, gp);
        for (int i = 0; i < 2; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.44f, outerSq * 0.44f, i * 45.f, 3, 27, 11, 0.f, 0.f, gp);
    } else if (pattern == DecoPattern::Tech || pattern == DecoPattern::Cosmic) {
        for (int i = 0; i < 2; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 45.f, 3, 24, (pattern == DecoPattern::Cosmic) ? 4 : 3, 0.f, 0.f, gp);
        for (int i = 0; i < 2; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.80f, outerSq * 0.80f, 22.5f + i * 45.f, 3, 25, 1, 0.f, 0.f, gp);
        out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.50f, outerSq * 0.50f, 0.f, 3, 26, 2, 0.f, 0.f, gp);
        out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.34f, outerSq * 0.34f, 45.f, 3, 27, 3, 0.f, 0.f, gp);
    } else if (pattern == DecoPattern::Neon) {
        for (int i = 0; i < 3; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 30.f, 3, 24, 4, 0.f, 0.f, gp);
        for (int i = 0; i < 3; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.86f, outerSq * 0.86f, i * 30.f, 3, 25, 1, 0.f, 0.f, gp);
        out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.38f, outerSq * 0.38f, 45.f, 3, 26, 3, 0.f, 0.f, gp);
    } else {
        int n = (pattern == DecoPattern::Layer3D || pattern == DecoPattern::Anathema) ? 4 : 3;
        float step = 90.f / static_cast<float>(n);
        for (int i = 0; i < n; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * step, 3, 24, (pattern == DecoPattern::Stripe && i == 1) ? 2 : 3, 0.f, 0.f, gp);
        for (int i = 0; i < n; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.82f, outerSq * 0.82f, i * step, 3, 25, 1, 0.f, 0.f, gp);
        for (int i = 0; i < 2; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.48f, outerSq * 0.48f, i * 45.f, 3, 26, (pattern == DecoPattern::Anathema) ? 5 : 2, 0.f, 0.f, gp);
    }

    int hubCol = (pattern == DecoPattern::Lineless) ? 1 :
        ((pattern == DecoPattern::BlackHole || pattern == DecoPattern::Fish) ? 11 :
        ((pattern == DecoPattern::Reef) ? 8 : 4));
    out += makeOrientedRect(tr, 0.f, 0.f, std::max(3.f, outerSq * 0.20f), std::max(3.f, outerSq * 0.20f), 45.f, 3, 28, hubCol, 0.f, 0.f, grpPivot.c_str());

    float trigX = std::max(0.f, tr.cx - 350.f);
    int spins = (sawIdx % 2 == 0) ? 180 : -180;
    out += makeRotateTrigger(trigX, tr.cy + 12.f, targetG, centerG, spins, 300.f);
}

// Gargantua-style smooth black hole: round event horizon, photon ring, lensing arches, tilted front/back accretion disk
static void appendBlackHole(
    std::string& out, float cx, float cy, float radius,
    GroupAllocator& ga, float trigXBase
) {
    int moveG = ga.alloc();
    std::string grp = fmt::format("99.{}", moveG);
    const char* gp = grp.c_str();

    const float tiltRad = -8.f * kDegToRad;
    const float tc = std::cos(tiltRad);
    const float ts = std::sin(tiltRad);

    auto putEllipseSeg = [&](float rx, float ry, float tRad, float dt, float thick, int zOrd, int ch, float mulLen = 1.15f) {
        float px = rx * std::cos(tRad);
        float py = ry * std::sin(tRad);
        float dx = -rx * std::sin(tRad);
        float dy = ry * std::cos(tRad);
        float wx = cx + px * tc + py * ts;
        float wy = cy - px * ts + py * tc;
        float tx = dx * tc + dy * ts;
        float ty = -dx * ts + dy * tc;
        float segLen = std::hypot(tx, ty) * dt * mulLen;
        float rot = std::atan2(-ty, tx) * kRadToDeg;
        out += makeWorldRect(wx, wy, segLen, thick, rot, -3, zOrd, ch, gp);
    };

    auto putSmoothDisc = [&](float r, int slices, int zOrd, int ch) {
        float halfStep = kPi / (2.f * static_cast<float>(slices));
        float w = 2.f * r * std::cos(halfStep);
        float h = 2.f * r * std::sin(halfStep) * 1.03f;
        float degStep = 180.f / static_cast<float>(slices);
        for (int i = 0; i < slices; ++i)
            out += makeWorldRect(cx, cy, w, h, i * degStep, -3, zOrd, ch, gp);
    };

    // 1. Ambient outer glow halo
    putSmoothDisc(radius * 2.10f, 10, -52, 10);
    putSmoothDisc(radius * 1.55f, 12, -50, 6);

    // 2. Gravitational lensing arches (halo curving above & below event horizon)
    const int ringSegs = 28;
    const float ringDt = (2.f * kPi) / static_cast<float>(ringSegs);
    for (int i = 0; i < ringSegs; ++i) {
        float t = i * ringDt;
        putEllipseSeg(radius * 1.06f, radius * 1.22f, t, ringDt, radius * 0.34f, -38, 6, 1.12f);
        putEllipseSeg(radius * 1.16f, radius * 1.30f, t, ringDt, radius * 0.026f, -36, 3, 1.20f);
        putEllipseSeg(radius * 0.98f, radius * 1.12f, t, ringDt, radius * 0.16f, -34, 7, 1.12f);
        putEllipseSeg(radius * 0.94f, radius * 1.06f, t, ringDt, radius * 0.062f, -32, 4, 1.22f);
        putEllipseSeg(radius * 0.94f, radius * 1.06f, t, ringDt, radius * 0.030f, -31, 17, 1.22f);
    }

    // 3. Tilted accretion disk (back half behind sphere, front half sweeping in front)
    const int diskSegs = 36;
    const float diskDt = (2.f * kPi) / static_cast<float>(diskSegs);
    for (int i = 0; i < diskSegs; ++i) {
        float t = (static_cast<float>(i) + 0.5f) * diskDt;
        bool front = (std::sin(t) < 0.f);
        float ds = front ? 1.16f : 0.92f;
        putEllipseSeg(radius * 2.75f, radius * 0.44f, t, diskDt, radius * 0.44f * ds, front ? -18 : -46, 6, 1.12f);
        putEllipseSeg(radius * 2.40f, radius * 0.36f, t, diskDt, radius * 0.24f * ds, front ? -16 : -44, 7, 1.12f);
        putEllipseSeg(radius * 2.15f, radius * 0.30f, t, diskDt, radius * 0.11f * ds, front ? -14 : -42, 4, 1.22f);
        putEllipseSeg(radius * 1.98f, radius * 0.25f, t, diskDt, radius * 0.052f * ds, front ? -12 : -40, 17, 1.22f);
    }

    // 4. Pitch-black round event horizon (32-gon) & razor-thin photon ring
    putSmoothDisc(radius * 0.80f, 16, -24, 11);
    const int photonSegs = 24;
    const float photonDt = (2.f * kPi) / static_cast<float>(photonSegs);
    for (int i = 0; i < photonSegs; ++i) {
        float t = i * photonDt;
        putEllipseSeg(radius * 0.82f, radius * 0.84f, t, photonDt, radius * 0.046f, -22, 4, 1.22f);
        putEllipseSeg(radius * 0.82f, radius * 0.84f, t, photonDt, radius * 0.022f, -21, 17, 1.22f);
    }

    out += makeMoveTrigger(std::max(0.f, trigXBase), cy + 72.f, moveG, 0.f, 18.f, 6.5f, 1);
}

static void appendSwimmingFish(
    std::string& out, float cx, float cy, float size,
    bool facingRight, int variant, bool addGlow,
    GroupAllocator& ga, float trigXBase
) {
    float u = size / 36.f;
    int swimG = ga.alloc();
    int bubG = ga.alloc();
    std::string grp = fmt::format("99.{}", swimG);
    std::string bGrp = fmt::format("99.{}", bubG);
    const char* gp = grp.c_str();
    const char* bgp = bGrp.c_str();

    if (addGlow) {
        out += makeFishPart(cx, cy, 0.f, 0.f, 44.f * u, 24.f * u, 0.f, facingRight, -44, 10, gp);
    }

    if (variant == 1) {
        out += makeFishPart(cx, cy, -23.f * u, 7.2f * u, 16.f * u, 7.2f * u, -26.f, facingRight, -42, 8, gp);
        out += makeFishPart(cx, cy, -25.f * u, 0.f, 18.f * u, 8.2f * u, 0.f, facingRight, -41, 9, gp);
        out += makeFishPart(cx, cy, -23.f * u, -7.2f * u, 16.f * u, 7.2f * u, 26.f, facingRight, -42, 8, gp);
        out += makeFishPart(cx, cy, -3.f * u, 11.2f * u, 15.f * u, 6.5f * u, -16.f, facingRight, -41, 9, gp);
    } else {
        out += makeFishPart(cx, cy, -20.5f * u, 5.0f * u, 12.5f * u, 5.2f * u, -28.f, facingRight, -42, 8, gp);
        out += makeFishPart(cx, cy, -20.5f * u, -5.0f * u, 12.5f * u, 5.2f * u, 28.f, facingRight, -42, 8, gp);
        out += makeFishPart(cx, cy, -23.f * u, 6.4f * u, 4.5f * u, 4.5f * u, -28.f, facingRight, -41, 9, gp);
        out += makeFishPart(cx, cy, -23.f * u, -6.4f * u, 4.5f * u, 4.5f * u, 28.f, facingRight, -41, 9, gp);
        out += makeFishPart(cx, cy, -2.f * u, 9.8f * u, 11.5f * u, 4.6f * u, -14.f, facingRight, -42, 9, gp);
    }

    out += makeFishPart(cx, cy, -2.f * u, -8.8f * u, 7.8f * u, 3.4f * u, 22.f, facingRight, -42, 9, gp);

    out += makeFishPart(cx, cy, 0.f, 0.f, 22.f * u, 15.f * u, 0.f, facingRight, -40, 8, gp);
    out += makeFishPart(cx, cy, 0.f, 6.2f * u, 13.f * u, 5.5f * u, 0.f, facingRight, -40, 8, gp);
    out += makeFishPart(cx, cy, 0.f, -6.2f * u, 13.f * u, 5.5f * u, 0.f, facingRight, -40, 8, gp);
    out += makeFishPart(cx, cy, 10.5f * u, 0.f, 10.6f * u, 10.6f * u, 45.f, facingRight, -40, 8, gp);
    out += makeFishPart(cx, cy, -10.5f * u, 0.f, 10.6f * u, 10.6f * u, 45.f, facingRight, -40, 8, gp);

    if (variant == 0) {
        out += makeFishPart(cx, cy, -0.5f * u, 0.f, 3.8f * u, 15.6f * u, 0.f, facingRight, -39, 9, gp);
        out += makeFishPart(cx, cy, 6.8f * u, 0.f, 2.6f * u, 12.2f * u, 0.f, facingRight, -39, 9, gp);
    } else if (variant == 2) {
        out += makeFishPart(cx, cy, -2.5f * u, -4.6f * u, 14.f * u, 5.2f * u, 0.f, facingRight, -39, 9, gp);
        out += makeFishPart(cx, cy, -4.5f * u, 2.6f * u, 5.4f * u, 5.4f * u, 45.f, facingRight, -38, 11, gp);
        out += makeFishPart(cx, cy, 3.0f * u, 3.8f * u, 3.4f * u, 3.4f * u, 45.f, facingRight, -38, 11, gp);
    } else {
        out += makeFishPart(cx, cy, -1.f * u, 0.f, 16.f * u, 2.2f * u, -6.f, facingRight, -39, 9, gp);
    }

    out += makeFishPart(cx, cy, 11.0f * u, 2.2f * u, 3.8f * u, 3.8f * u, 45.f, facingRight, -37, 9, gp);
    out += makeFishPart(cx, cy, 11.7f * u, 2.2f * u, 2.0f * u, 2.0f * u, 45.f, facingRight, -36, 11, gp);

    out += makeFishPart(cx, cy, 20.5f * u, 5.5f * u, 3.4f * u, 3.4f * u, 45.f, facingRight, -38, 9, bgp);
    out += makeFishPart(cx, cy, 24.5f * u, 10.5f * u, 2.2f * u, 2.2f * u, 45.f, facingRight, -38, 9, bgp);

    float tx = std::max(0.f, trigXBase);
    float swimDX = facingRight ? 185.f : -140.f;
    float swimDY = (variant == 1) ? 14.f : ((variant == 2) ? -12.f : 8.f);
    out += makeMoveTrigger(tx, cy + 28.f, swimG, swimDX, swimDY, 11.5f, 1);
    out += makeMoveTrigger(tx, cy + 48.f, bubG, facingRight ? 18.f : -14.f, 54.f, 6.5f, 1);
}

static void appendAccurateBackground(
    std::string& out, const DecoTheme& theme, bool isAquatic,
    float minX, float maxX, float minY, float maxY
) {
    float bgX0 = minX - 520.f;
    float bgX1 = maxX + 520.f;
    float bgW = bgX1 - bgX0;
    float bgCX = (bgX0 + bgX1) * 0.5f;

    float bgY0 = (minY < 0.f) ? (minY - 180.f) : 0.f;
    float bgY1 = std::max(380.f, maxY + 340.f);
    float bgH = bgY1 - bgY0;

    const int bands = 6;
    const int bandCh[6] = {1000, 12, 13, 14, 15, 16};
    float bandH = bgH / static_cast<float>(bands);
    for (int i = 0; i < bands; ++i) {
        float by = bgY0 + (i + 0.5f) * bandH;
        out += makeWorldRect(bgCX, by, bgW, bandH + 2.0f, 0.f, -3, -90 + i, bandCh[i]);
    }

    int spanCount = std::clamp(static_cast<int>(std::ceil(bgW / 240.f)), 4, 14);
    float stepX = bgW / static_cast<float>(spanCount);

    if (isAquatic) {
        for (int i = 0; i < spanCount; ++i) {
            float px = bgX0 + (i + 0.5f) * stepX;
            if (i % 2 == 0) {
                float rayAng = (i % 4 == 0) ? 14.f : 9.f;
                out += makeWorldRect(px, bgY0 + bgH * 0.52f, 38.f, bgH * 1.35f, rayAng, -3, -74, 10);
            }
            float kh = 52.f + ((i * 53) % 68);
            out += makeWorldRect(px - 22.f, bgY0 + kh * 0.5f, 11.f, kh, 6.f, -3, -72, 12);
            out += makeWorldRect(px - 10.f, bgY0 + kh * 0.35f, 8.f, kh * 0.72f, -8.f, -3, -72, 13);
            float bx = px + ((i * 47) % 100) - 50.f;
            float by = bgY0 + 60.f + ((i * 83) % 175);
            out += makeWorldRect(bx, by, 4.2f, 4.2f, 45.f, -3, -64, 9);
            out += makeWorldRect(bx + 12.f, by + 26.f, 2.6f, 2.6f, 45.f, -3, -64, 9);
        }
    } else if (theme.isDark) {
        for (int i = 0; i < spanCount; ++i) {
            float px = bgX0 + (i + 0.5f) * stepX;
            float ph = 90.f + ((i * 67) % 140);
            float pw = 36.f + ((i * 29) % 44);
            out += makeWorldRect(px, bgY0 + ph * 0.5f, pw, ph, 0.f, -3, -72, 14);
            out += makeWorldRect(px, bgY0 + ph, pw * 0.9f, 2.5f, 0.f, -3, -70, 10);
            if (i % 2 == 0) {
                float sx = px + 35.f;
                float sy = bgY0 + bgH * 0.55f + ((i * 37) % 90) - 45.f;
                out += makeWorldRect(sx, sy, 210.f, 22.f, -24.f, -3, -68, 10);
            }
            float stx = px + ((i * 53) % 110) - 55.f;
            float sty = bgY0 + bgH * 0.42f + ((i * 89) % 145);
            float sts = (i % 3 == 0) ? 4.2f : 2.6f;
            out += makeWorldRect(stx, sty, sts, sts, 45.f, -3, -64, 7);
        }
    } else {
        for (int i = 0; i < spanCount; ++i) {
            float px = bgX0 + (i + 0.5f) * stepX;
            if (i % 2 == 0) {
                out += makeWorldRect(px, bgY0 + bgH * 0.5f, 44.f, bgH * 1.4f, 18.f, -3, -74, 10);
            }
            float hh = 26.f + ((i * 41) % 36);
            out += makeWorldRect(px, bgY0 + hh * 0.5f, stepX + 2.f, hh, 0.f, -3, -72, 12);
        }
    }
}

struct SolidInfo {
    GameObject* obj;
    float x;
    float y;
    float rot;
    float sx;
    float sy;
};

struct CellKey {
    int x;
    int y;
    bool operator==(const CellKey& o) const { return x == o.x && y == o.y; }
};

struct CellKeyHash {
    size_t operator()(const CellKey& k) const {
        return (static_cast<size_t>(k.x) * 73856093u) ^ (static_cast<size_t>(k.y) * 19349663u);
    }
};

struct DecoCounts {
    int blocks = 0;
    int spikes = 0;
    int saws = 0;
    int slopes = 0;
    int blackHoles = 0;
    int fish = 0;
    bool builtBG = false;
};

static std::string buildAutoDecoString(
    CCArray* selectedObjs, DecoPattern pattern, int themeIdx,
    LevelEditorLayer* editorLayer,
    bool applyBG, bool addGlow, bool addShadow, bool addBlackHole, bool addFish, bool hideOri,
    DecoCounts& counts
) {
    counts = {};
    const auto& theme = kThemes[std::clamp(themeIdx, 0, static_cast<int>(kThemes.size()) - 1)];
    bool spawnBH = addBlackHole || (pattern == DecoPattern::BlackHole);
    bool spawnFish = addFish || (pattern == DecoPattern::Fish) || (pattern == DecoPattern::Reef);
    bool isAquatic = theme.isAquatic || spawnFish;

    std::string result;
    result.reserve(24576);

    int colorTrigIdx = 0;
    auto pushColorChannel = [&](int ch, ccColor3B col, bool blending, float opacity = 1.f) {
        setChannelColor(editorLayer, ch, col, blending, opacity);
        result += makeColorTrigger(0.f, 380.f + (colorTrigIdx++ * 18.f), ch, col, blending, opacity);
    };

    if (applyBG && editorLayer) {
        ccColor3B glowOuter = blendColor(theme.accent, theme.trim, 0.35f);
        ccColor3B glowInner = blendColor(theme.accent, {255, 255, 255}, 0.35f);
        ccColor3B hotCore = blendColor(theme.accent, {255, 255, 255}, 0.78f);
        ccColor3B bgEnergy = (theme.isDark || isAquatic)
            ? blendColor(theme.accent, theme.fishAlt, 0.35f)
            : ccColor3B{255, 255, 255};

        pushColorChannel(1, theme.block, false, 1.f);
        pushColorChannel(2, theme.inner, false, 1.f);
        pushColorChannel(3, theme.trim, false, 1.f);
        pushColorChannel(4, theme.accent, false, 1.f);
        pushColorChannel(5, theme.shadow, false, 1.f);
        pushColorChannel(6, glowOuter, true, theme.isDark ? 0.16f : 0.11f);
        pushColorChannel(7, glowInner, true, theme.isDark ? 0.34f : 0.22f);
        pushColorChannel(8, theme.fishMain, false, 1.f);
        pushColorChannel(9, theme.fishAlt, false, 1.f);
        pushColorChannel(10, bgEnergy, true, theme.isDark ? 0.13f : 0.09f);
        pushColorChannel(11, {0, 0, 0}, false, 1.f);
        pushColorChannel(17, hotCore, false, 1.f);

        pushColorChannel(1000, theme.bg, false, 1.f);
        pushColorChannel(12, blendColor(theme.bg, theme.bgTop, 0.20f), false, 1.f);
        pushColorChannel(13, blendColor(theme.bg, theme.bgTop, 0.40f), false, 1.f);
        pushColorChannel(14, blendColor(theme.bg, theme.bgTop, 0.60f), false, 1.f);
        pushColorChannel(15, blendColor(theme.bg, theme.bgTop, 0.80f), false, 1.f);
        pushColorChannel(16, theme.bgTop, false, 1.f);

        pushColorChannel(1001, theme.ground1, false, 1.f);
        pushColorChannel(1002, theme.line, false, 1.f);
        pushColorChannel(1003, theme.trim, false, 1.f);
        pushColorChannel(1004, theme.block, false, 1.f);
        pushColorChannel(1007, blendColor(theme.bg, theme.accent, 0.25f), false, 1.f);
        pushColorChannel(1009, theme.ground2, false, 1.f);
        pushColorChannel(1013, blendColor(theme.bg, theme.ground1, 0.35f), false, 1.f);
        pushColorChannel(1014, blendColor(theme.bg, theme.ground2, 0.45f), false, 1.f);
    }

    std::vector<SolidInfo> solids;
    std::unordered_map<CellKey, std::vector<size_t>, CellKeyHash> grid;
    std::vector<GameObject*> spikes;
    std::vector<GameObject*> saws;
    std::vector<GameObject*> slopes;

    float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
    auto expandBounds = [&](float x, float y) {
        if (x < minX) minX = x;
        if (x > maxX) maxX = x;
        if (y < minY) minY = y;
        if (y > maxY) maxY = y;
    };

    for (auto* obj : CCArrayExt<GameObject*>(selectedObjs)) {
        if (!obj) continue;
        if (obj->m_objectID == 31) continue;

        CCPoint pos = obj->getPosition();
        if (obj->m_objectType == GameObjectType::Solid) {
            float sx = std::max(0.15f, std::abs(obj->getScaleX()));
            float sy = std::max(0.15f, std::abs(obj->getScaleY()));
            float r = obj->getRotation();

            size_t idx = solids.size();
            solids.push_back({obj, pos.x, pos.y, r, sx, sy});
            CellKey key{
                static_cast<int>(std::floor(pos.x / 30.f)),
                static_cast<int>(std::floor(pos.y / 30.f))
            };
            grid[key].push_back(idx);
            expandBounds(pos.x, pos.y);
        } else if (obj->m_objectType == GameObjectType::Slope) {
            slopes.push_back(obj);
            expandBounds(pos.x, pos.y);
        } else if (obj->m_objectType == GameObjectType::Hazard || obj->m_objectType == GameObjectType::AnimatedHazard) {
            if (isSawObject(obj)) saws.push_back(obj);
            else spikes.push_back(obj);
            expandBounds(pos.x, pos.y);
        }
    }

    counts.blocks = static_cast<int>(solids.size());
    counts.spikes = static_cast<int>(spikes.size());
    counts.saws = static_cast<int>(saws.size());
    counts.slopes = static_cast<int>(slopes.size());

    if (solids.empty() && spikes.empty() && saws.empty() && slopes.empty()) {
        return applyBG ? result : "";
    }

    GroupAllocator ga{findNextFreeGroupID(editorLayer)};

    if (applyBG) {
        appendAccurateBackground(result, theme, isAquatic, minX, maxX, minY, maxY);
        counts.builtBG = true;
    }

    if (spawnBH) {
        float spanW = maxX - minX;
        int bhCount = (spanW < 900.f) ? 1 : ((spanW < 1800.f) ? 2 : 3);
        float centerY = std::max(175.f, (minY + maxY) * 0.5f + 68.f);
        float radius = (bhCount == 1) ? 74.f : 64.f;
        for (int i = 0; i < bhCount; ++i) {
            float t = (bhCount == 1) ? 0.5f : (static_cast<float>(i) + 0.5f) / static_cast<float>(bhCount);
            float bhX = minX + spanW * t;
            float bhY = centerY + ((i & 1) ? -22.f : 18.f);
            appendBlackHole(result, bhX, bhY, radius, ga, bhX - 420.f);
        }
        counts.blackHoles = bhCount;
    }

    if (spawnFish) {
        float spanW = maxX - minX;
        int fishCount = std::clamp(static_cast<int>(std::ceil(spanW / 240.f)) + 2, 3, 7);
        float baseY = std::max(95.f, minY + 45.f);
        for (int i = 0; i < fishCount; ++i) {
            float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(fishCount);
            float fx = minX + spanW * t;
            float fy = baseY + static_cast<float>((i * 53) % 130);
            if (spawnBH && (i % 2 == 0)) fy = std::max(72.f, baseY + 18.f);
            float fSize = 26.f + static_cast<float>((i * 11) % 18);
            bool facingRight = (i % 2 == 0);
            int variant = i % 3;
            appendSwimmingFish(result, fx, fy, fSize, facingRight, variant, addGlow, ga, fx - 380.f);
        }
        counts.fish = fishCount;
    }

    auto hasNeighborAt = [&](const SolidInfo& cur, float lx, float ly) -> bool {
        float rad = cur.rot * kDegToRad;
        float c = std::cos(rad);
        float sn = std::sin(rad);
        float tx = cur.x + (lx * cur.sx) * c + (ly * cur.sy) * sn;
        float ty = cur.y - (lx * cur.sx) * sn + (ly * cur.sy) * c;
        float tol = 8.f * std::max(cur.sx, cur.sy);

        int cx = static_cast<int>(std::floor(tx / 30.f));
        int cy = static_cast<int>(std::floor(ty / 30.f));
        int radCells = std::clamp(static_cast<int>(std::ceil(std::max(cur.sx, cur.sy) * 1.1f)), 1, 2);

        for (int dx = -radCells; dx <= radCells; ++dx) {
            for (int dy = -radCells; dy <= radCells; ++dy) {
                auto it = grid.find({cx + dx, cy + dy});
                if (it == grid.end()) continue;
                for (size_t ni : it->second) {
                    const auto& o = solids[ni];
                    if (std::abs(o.x - cur.x) < 1.f && std::abs(o.y - cur.y) < 1.f) continue;
                    if (std::abs(o.sx - cur.sx) > 0.25f || std::abs(o.sy - cur.sy) > 0.25f) continue;
                    if (std::abs(o.x - tx) <= tol && std::abs(o.y - ty) <= tol) {
                        return true;
                    }
                }
            }
        }
        return false;
    };

    bool drawShadow = addShadow || (pattern == DecoPattern::Shadow);

    for (const auto& b : solids) {
        bool hasTop = hasNeighborAt(b, 0.f, 30.f);
        bool hasBottom = hasNeighborAt(b, 0.f, -30.f);
        bool hasLeft = hasNeighborAt(b, -30.f, 0.f);
        bool hasRight = hasNeighborAt(b, 30.f, 0.f);

        float bx0 = hasLeft ? -15.45f : -15.0f;
        float bx1 = hasRight ? 15.45f : 15.0f;
        float by0 = hasBottom ? -15.45f : -15.0f;
        float by1 = hasTop ? 15.45f : 15.0f;

        int gx = static_cast<int>(std::round(b.x / (30.f * b.sx)));
        int gy = static_cast<int>(std::round(b.y / (30.f * b.sy)));
        bool checker = ((gx + gy) & 1) == 0;

        if (drawShadow) {
            result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, by0, by1, 1, 5, 5, 4.0f, -4.5f);
        }

        if (addGlow) {
            ObjTransform btr{b.x, b.y, b.rot, false, false};
            float bw = (bx1 - bx0) * b.sx;
            float bh = (by1 - by0) * b.sy;
            float gThk = (pattern == DecoPattern::Lineless) ? 3.8f : 4.8f;
            if (!hasTop) appendGlowBar(result, btr, (bx0 + bx1) * 0.5f * b.sx, 15.f * b.sy, bw, gThk, 0.f, true);
            if (!hasBottom) appendGlowBar(result, btr, (bx0 + bx1) * 0.5f * b.sx, -15.f * b.sy, bw, gThk, 0.f, true);
            if (!hasLeft) appendGlowBar(result, btr, -15.f * b.sx, (by0 + by1) * 0.5f * b.sy, bh, gThk, 0.f, false);
            if (!hasRight) appendGlowBar(result, btr, 15.f * b.sx, (by0 + by1) * 0.5f * b.sy, bh, gThk, 0.f, false);
        }

        int baseCol = (pattern == DecoPattern::BlackHole) ? 11 : 1;
        result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, by0, by1, 3, 10, baseCol);

        switch (pattern) {
            case DecoPattern::Lineless:
                break;
            case DecoPattern::BevelCap:
                if (!hasTop) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 9.2f, 15.0f, 3, 16, 3);
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 13.0f, 15.0f, 3, 18, 4);
                }
                if (!hasBottom)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, -15.0f, -10.5f, 3, 16, 5);
                if (!hasLeft)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -12.4f, hasBottom ? -15.45f : -10.5f, hasTop ? 15.45f : 9.2f, 3, 15, 2);
                if (!hasRight)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 12.4f, 15.0f, hasBottom ? -15.45f : -10.5f, hasTop ? 15.45f : 9.2f, 3, 15, 2);
                break;
            case DecoPattern::Layer3D: {
                float px0 = hasLeft ? -15.45f : -10.2f;
                float px1 = hasRight ? 15.45f : 10.2f;
                float py0 = hasBottom ? -15.45f : -10.2f;
                float py1 = hasTop ? 15.45f : 10.2f;
                result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, px0, px1, py0, py1, 3, 12, 2);
                if (!hasTop) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, px0, px1, 8.2f, 10.4f, 3, 16, 3);
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 13.0f, 15.0f, 3, 18, 4);
                }
                if (!hasBottom)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, px0, px1, -10.4f, -8.2f, 3, 16, 5);
                if (!hasLeft)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -10.4f, -8.2f, py0, py1, 3, 16, 3);
                if (!hasRight)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 8.2f, 10.4f, py0, py1, 3, 16, 3);
                break;
            }
            case DecoPattern::Stripe:
                if (checker)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, by0, by1, 3, 11, 2);
                if (!hasTop) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 12.2f, 15.0f, 3, 17, 4);
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 8.0f, 9.8f, 3, 16, 3);
                }
                if (!hasBottom) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, -15.0f, -12.6f, 3, 17, 3);
                if (!hasLeft) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -12.6f, by0, by1, 3, 16, 3);
                if (!hasRight) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 12.6f, 15.0f, by0, by1, 3, 16, 3);
                if (!hasTop && !hasLeft) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -11.5f, -7.8f, 7.8f, 11.5f, 3, 20, 4);
                if (!hasTop && !hasRight) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 7.8f, 11.5f, 7.8f, 11.5f, 3, 20, 4);
                if (!hasBottom && !hasLeft) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -11.5f, -7.8f, -11.5f, -7.8f, 3, 20, 4);
                if (!hasBottom && !hasRight) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 7.8f, 11.5f, -11.5f, -7.8f, 3, 20, 4);
                break;
            case DecoPattern::Tech: {
                float px0 = hasLeft ? -15.45f : -11.6f;
                float px1 = hasRight ? 15.45f : 11.6f;
                float py0 = hasBottom ? -15.45f : -11.6f;
                float py1 = hasTop ? 15.45f : 11.6f;
                result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, px0, px1, py0, py1, 3, 12, 2);
                if (!hasTop) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 12.8f, 15.0f, 3, 18, 3);
                if (!hasBottom) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, -15.0f, -12.8f, 3, 18, 3);
                if (!hasLeft) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -12.8f, by0, by1, 3, 18, 3);
                if (!hasRight) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 12.8f, 15.0f, by0, by1, 3, 18, 3);
                if (checker) {
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, 7.4f, 3, 19, 3);
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, 3.6f, 3, 20, 4);
                } else {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -5.5f, 5.5f, -1.1f, 1.1f, 3, 19, 3);
                }
                break;
            }
            case DecoPattern::Shadow:
                if (!hasTop) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 12.6f, 15.0f, 3, 18, 4);
                if (!hasLeft) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -13.0f, by0, by1, 3, 16, 3);
                if (!hasRight) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 13.0f, 15.0f, by0, by1, 3, 16, 3);
                break;
            case DecoPattern::BlackHole:
                if (!hasTop) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 11.8f, 15.0f, 3, 16, 3);
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 13.4f, 15.0f, 3, 18, 4);
                }
                if (!hasBottom) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, -15.0f, -12.6f, 3, 16, 3);
                if (!hasLeft) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -12.6f, by0, by1, 3, 16, 3);
                if (!hasRight) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 12.6f, 15.0f, by0, by1, 3, 16, 3);
                if (checker) {
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, 10.f, 3, 12, 6);
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, 4.6f, 3, 14, 1);
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, -7.f, 6.f, 2.2f, 3, 15, 4);
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 7.f, -5.f, 1.8f, 3, 15, 3);
                }
                break;
            case DecoPattern::Anathema: {
                float px0 = hasLeft ? -15.45f : -10.5f;
                float px1 = hasRight ? 15.45f : 10.5f;
                float py0 = hasBottom ? -15.45f : -10.5f;
                float py1 = hasTop ? 15.45f : 10.5f;
                result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, px0, px1, py0, py1, 3, 12, 5);
                if (checker) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -5.5f, 5.5f, -5.5f, 5.5f, 3, 13, 11);
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -5.5f, 5.5f, 4.2f, 5.6f, 3, 14, 3);
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -5.5f, 5.5f, -5.6f, -4.2f, 3, 14, 3);
                }
                if (!hasTop) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 11.4f, 15.0f, 3, 16, 3);
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 13.6f, 15.0f, 3, 18, 4);
                }
                if (!hasBottom) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, -15.0f, -12.0f, 3, 16, 2);
                if (!hasLeft) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -12.4f, by0, by1, 3, 16, 2);
                if (!hasRight) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 12.4f, 15.0f, by0, by1, 3, 16, 2);
                break;
            }
            case DecoPattern::Cosmic: {
                float px0 = hasLeft ? -15.45f : -11.f;
                float px1 = hasRight ? 15.45f : 11.f;
                float py0 = hasBottom ? -15.45f : -11.f;
                float py1 = hasTop ? 15.45f : 11.f;
                result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, px0, px1, py0, py1, 3, 12, 2);
                result += makeOrientedRect({b.x, b.y, b.rot, false, false}, 0.f, 0.f, 22.f * b.sx, 1.8f * b.sy, 45.f, 3, 13, 3);
                result += makeOrientedRect({b.x, b.y, b.rot, false, false}, 0.f, 0.f, 22.f * b.sx, 1.8f * b.sy, -45.f, 3, 13, 3);
                result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, checker ? 8.f : 5.f, 3, 14, 1);
                result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, checker ? 4.f : 2.5f, 3, 15, 4);
                if (!hasTop) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 13.0f, 15.0f, 3, 18, 4);
                if (!hasBottom) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, -15.0f, -13.0f, 3, 18, 3);
                if (!hasLeft) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -13.0f, by0, by1, 3, 18, 3);
                if (!hasRight) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 13.0f, 15.0f, by0, by1, 3, 18, 3);
                break;
            }
            case DecoPattern::Neon:
                if (!hasTop) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 13.2f, 15.0f, 3, 18, 4);
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 10.2f, 11.4f, 3, 17, 3);
                }
                if (!hasBottom) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, -15.0f, -13.2f, 3, 18, 4);
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, -11.4f, -10.2f, 3, 17, 3);
                }
                if (!hasLeft) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -13.2f, by0, by1, 3, 18, 4);
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -11.4f, -10.2f, by0, by1, 3, 17, 3);
                }
                if (!hasRight) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 13.2f, 15.0f, by0, by1, 3, 18, 4);
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 10.2f, 11.4f, by0, by1, 3, 17, 3);
                }
                break;
            case DecoPattern::Fish: {
                result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, -7.2f, -5.2f, 9.0f, 3, 12, 3);
                result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, -7.2f, -3.5f, 8.4f, 3, 13, checker ? 1 : 2);
                result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 7.2f, -5.2f, 9.0f, 3, 12, 3);
                result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 7.2f, -3.5f, 8.4f, 3, 13, checker ? 1 : 2);
                result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 4.5f, 9.0f, 3, 14, 3);
                result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 6.2f, 8.4f, 3, 15, checker ? 2 : 1);
                if (checker) {
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 6.2f, 2.2f, 3, 16, 9);
                }
                if (!hasTop) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 10.8f, 15.0f, 3, 17, 3);
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 13.2f, 15.0f, 3, 18, 4);
                }
                if (!hasBottom) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, -15.0f, -12.4f, 3, 17, 5);
                if (!hasLeft) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -12.8f, by0, by1, 3, 17, 3);
                if (!hasRight) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 12.8f, 15.0f, by0, by1, 3, 17, 3);
                break;
            }
            case DecoPattern::Reef: {
                float px0 = hasLeft ? -15.45f : -11.4f;
                float px1 = hasRight ? 15.45f : 11.4f;
                float py0 = hasBottom ? -15.45f : -11.4f;
                result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, px0, px1, py0, 2.5f, 3, 12, 2);
                if (checker) {
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, -4.5f, 3.0f, 5.0f, 3, 14, 9);
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, -4.5f, 3.0f, 2.8f, 3, 15, 2);
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 5.5f, -3.5f, 3.0f, 3, 14, 9);
                } else {
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 4.0f, 4.0f, 3.2f, 3, 14, 9);
                }
                if (!hasTop) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 9.8f, 15.0f, 3, 17, 3);
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 13.0f, 15.0f, 3, 18, 4);
                }
                if (!hasBottom) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, -15.0f, -12.0f, 3, 17, 5);
                if (!hasLeft) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -12.8f, by0, by1, 3, 16, 3);
                if (!hasRight) result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 12.8f, 15.0f, by0, by1, 3, 16, 3);
                break;
            }
        }

        if (hideOri) hideOriginalObject(b.obj);
    }

    auto extractSize = [](GameObject* obj) -> CCSize {
        float sx = std::max(0.15f, std::abs(obj->getScaleX()));
        float sy = std::max(0.15f, std::abs(obj->getScaleY()));
        CCSize sz = obj->getContentSize();
        float w = (sz.width >= 4.f) ? sz.width * sx : 30.f * sx;
        float h = (sz.height >= 4.f) ? sz.height * sy : 30.f * sy;
        return {w, h};
    };

    for (auto* obj : slopes) {
        CCPoint pos = obj->getPosition();
        CCSize sz = extractSize(obj);
        ObjTransform tr{pos.x, pos.y, obj->getRotation(), obj->isFlipX(), obj->isFlipY()};
        appendSlopeDeco(result, tr, sz.width, sz.height, pattern, drawShadow, addGlow);
        if (hideOri) hideOriginalObject(obj);
    }

    for (auto* obj : spikes) {
        CCPoint pos = obj->getPosition();
        CCSize sz = extractSize(obj);
        ObjTransform tr{pos.x, pos.y, obj->getRotation(), obj->isFlipX(), obj->isFlipY()};
        appendSpikeDeco(result, tr, sz.width, sz.height, pattern, drawShadow, addGlow);
        if (hideOri) hideOriginalObject(obj);
    }

    int sawIdx = 0;
    for (auto* obj : saws) {
        CCPoint pos = obj->getPosition();
        CCSize sz = extractSize(obj);
        float radius = std::max(sz.width, sz.height) * 0.5f;
        ObjTransform tr{pos.x, pos.y, obj->getRotation(), obj->isFlipX(), obj->isFlipY()};
        appendSawDeco(result, tr, radius, pattern, drawShadow, addGlow, ga, sawIdx++);
        if (hideOri) hideOriginalObject(obj);
    }

    return result;
}

static CCNode* makeRoundedPanel(float w, float h, ccColor3B bgCol, GLubyte bgOp, ccColor3B borderCol, GLubyte borderOp, float borderPad = 1.6f) {
    auto root = CCNode::create();
    root->setContentSize({w, h});
    root->setAnchorPoint({0.5f, 0.5f});

    auto border = CCScale9Sprite::create("square02b_001.png");
    border->setContentSize({(w + borderPad * 2.f) * 2.f, (h + borderPad * 2.f) * 2.f});
    border->setScale(0.5f);
    border->setColor(borderCol);
    border->setOpacity(borderOp);
    border->setPosition({w * 0.5f, h * 0.5f});
    root->addChild(border, 0);

    auto bg = CCScale9Sprite::create("square02b_001.png");
    bg->setContentSize({w * 2.f, h * 2.f});
    bg->setScale(0.5f);
    bg->setColor(bgCol);
    bg->setOpacity(bgOp);
    bg->setPosition({w * 0.5f, h * 0.5f});
    root->addChild(bg, 1);

    return root;
}

static CCLayerColor* makeRectNode(float x, float y, float w, float h, ccColor3B col, GLubyte op = 255) {
    auto node = CCLayerColor::create({col.r, col.g, col.b, op}, w, h);
    node->setPosition({x, y});
    return node;
}

static CCLayerColor* makeRotRectNode(float cx, float cy, float w, float h, float rotDeg, ccColor3B col, GLubyte op = 255) {
    auto node = CCLayerColor::create({col.r, col.g, col.b, op}, w, h);
    node->ignoreAnchorPointForPosition(false);
    node->setAnchorPoint({0.5f, 0.5f});
    node->setPosition({cx, cy});
    node->setRotation(rotDeg);
    return node;
}

class AutoDecoPopup : public geode::Popup {
protected:
    EditorUI* m_editorUI = nullptr;
    DecoPattern m_pattern = DecoPattern::Fish;
    int m_themeIdx = 12;
    bool m_applyBG = true;
    bool m_addGlow = true;
    bool m_addShadow = false;
    bool m_addBlackHole = false;
    bool m_addFish = true;
    bool m_hideOri = true;

    std::array<CCScale9Sprite*, 12> m_patternBorders{};
    std::array<CCScale9Sprite*, 12> m_patternBgs{};
    std::array<CCScale9Sprite*, 16> m_themeBorders{};

    CCNode* m_previewCanvas = nullptr;
    CCLayerColor* m_accentLine = nullptr;
    CCScale9Sprite* m_applyBg = nullptr;
    CCLabelBMFont* m_previewThemeLbl = nullptr;
    CCLabelBMFont* m_previewPatternLbl = nullptr;

    struct ToggleRefs {
        CCScale9Sprite* bg = nullptr;
        CCLayerColor* led = nullptr;
        CCLabelBMFont* lbl = nullptr;
    };
    ToggleRefs m_glowRef, m_shdwRef, m_bhRef, m_fishRef, m_bgRef, m_hideRef;

    bool init(EditorUI* editorUI) {
        if (!Popup::init(468.f, 286.f)) return false;
        m_editorUI = editorUI;

        if (m_bgSprite) {
            m_bgSprite->setColor({18, 20, 32});
        }
        this->setTitle("Vox Auto Deco v6.2");

        auto size = m_mainLayer->getContentSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu, 10);

        auto sub = CCLabelBMFont::create("Blok | Spike | Saw Mutar | Slope | Fish | Gargantua BH | BG", "chatFont.fnt");
        sub->setScale(0.45f);
        sub->setColor({168, 182, 214});
        sub->setPosition({size.width * 0.5f, 250.f});
        m_mainLayer->addChild(sub);

        m_accentLine = makeRectNode(16.f, 239.f, 436.f, 1.5f, kThemes[m_themeIdx].accent, 215);
        m_mainLayer->addChild(m_accentLine);

        auto lblPat = CCLabelBMFont::create("DESAIN (12)", "bigFont.fnt");
        lblPat->setScale(0.24f);
        lblPat->setAnchorPoint({0.f, 0.5f});
        lblPat->setColor({195, 206, 232});
        lblPat->setPosition({16.f, 228.f});
        m_mainLayer->addChild(lblPat);

        const float patXs[4] = {49.f, 121.f, 193.f, 265.f};
        const float patYs[3] = {211.f, 187.5f, 164.f};
        for (int i = 0; i < 12; ++i) {
            float w = 66.f, h = 19.5f;
            auto card = CCNode::create();
            card->setContentSize({w, h});
            card->setAnchorPoint({0.5f, 0.5f});

            auto border = CCScale9Sprite::create("square02b_001.png");
            border->setContentSize({(w + 2.6f) * 2.f, (h + 2.6f) * 2.f});
            border->setScale(0.5f);
            border->setPosition({w * 0.5f, h * 0.5f});
            card->addChild(border, 0);

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setPosition({w * 0.5f, h * 0.5f});
            card->addChild(bg, 1);

            auto lbl = CCLabelBMFont::create(kPatternShort[i], "bigFont.fnt");
            lbl->setScale(0.21f);
            lbl->setColor({236, 242, 255});
            lbl->setPosition({w * 0.5f, h * 0.5f + 0.5f});
            card->addChild(lbl, 2);

            m_patternBorders[i] = border;
            m_patternBgs[i] = bg;

            auto btn = CCMenuItemSpriteExtra::create(card, this, menu_selector(AutoDecoPopup::onSelectPattern));
            btn->setTag(i);
            btn->setPosition({patXs[i % 4], patYs[i / 4]});
            menu->addChild(btn);
        }

        auto lblCol = CCLabelBMFont::create("PALET WARNA (16)", "bigFont.fnt");
        lblCol->setScale(0.24f);
        lblCol->setAnchorPoint({0.f, 0.5f});
        lblCol->setColor({195, 206, 232});
        lblCol->setPosition({16.f, 144.f});
        m_mainLayer->addChild(lblCol);

        const float colXs[4] = {49.f, 121.f, 193.f, 265.f};
        const float colYs[4] = {126.f, 101.5f, 77.f, 52.5f};
        for (int i = 0; i < 16; ++i) {
            float w = 66.f, h = 21.f;
            auto card = CCNode::create();
            card->setContentSize({w, h});
            card->setAnchorPoint({0.5f, 0.5f});

            auto border = CCScale9Sprite::create("square02b_001.png");
            border->setContentSize({(w + 2.4f) * 2.f, (h + 2.4f) * 2.f});
            border->setScale(0.5f);
            border->setPosition({w * 0.5f, h * 0.5f});
            card->addChild(border, 0);

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setColor({30, 33, 50});
            bg->setPosition({w * 0.5f, h * 0.5f});
            card->addChild(bg, 1);

            card->addChild(makeRectNode(6.f, 10.5f, 17.5f, 7.f, kThemes[i].bg), 2);
            card->addChild(makeRectNode(24.25f, 10.5f, 17.5f, 7.f, kThemes[i].block), 2);
            card->addChild(makeRectNode(42.5f, 10.5f, 17.5f, 7.f, kThemes[i].isAquatic ? kThemes[i].fishMain : kThemes[i].accent), 2);

            auto nameLbl = CCLabelBMFont::create(kThemes[i].shortName, "chatFont.fnt");
            nameLbl->setScale(0.37f);
            nameLbl->setColor({230, 236, 250});
            nameLbl->setPosition({w * 0.5f, 5.5f});
            card->addChild(nameLbl, 2);

            m_themeBorders[i] = border;

            auto btn = CCMenuItemSpriteExtra::create(card, this, menu_selector(AutoDecoPopup::onSelectTheme));
            btn->setTag(i);
            btn->setPosition({colXs[i % 4], colYs[i / 4]});
            menu->addChild(btn);
        }

        auto previewPanel = makeRoundedPanel(140.f, 186.f, {26, 29, 44}, 248, {68, 76, 112}, 220, 1.5f);
        previewPanel->setPosition({382.f, 135.f});
        m_mainLayer->addChild(previewPanel);

        auto pvHdr = CCLabelBMFont::create("LIVE PREVIEW", "bigFont.fnt");
        pvHdr->setScale(0.23f);
        pvHdr->setColor({178, 190, 224});
        pvHdr->setPosition({70.f, 173.f});
        previewPanel->addChild(pvHdr, 3);

        m_previewCanvas = CCNode::create();
        m_previewCanvas->setContentSize({122.f, 122.f});
        m_previewCanvas->setPosition({9.f, 43.f});
        previewPanel->addChild(m_previewCanvas, 3);

        m_previewThemeLbl = CCLabelBMFont::create("", "goldFont.fnt");
        m_previewThemeLbl->setScale(0.39f);
        m_previewThemeLbl->setPosition({70.f, 29.f});
        previewPanel->addChild(m_previewThemeLbl, 3);

        m_previewPatternLbl = CCLabelBMFont::create("", "chatFont.fnt");
        m_previewPatternLbl->setScale(0.45f);
        m_previewPatternLbl->setColor({195, 208, 236});
        m_previewPatternLbl->setPosition({70.f, 15.f});
        previewPanel->addChild(m_previewPatternLbl, 3);

        auto makeToggleBtn = [&](float cx, const char* txt, SEL_MenuHandler cb, ToggleRefs& ref) {
            float w = 44.f, h = 24.f;
            auto node = CCNode::create();
            node->setContentSize({w, h});
            node->setAnchorPoint({0.5f, 0.5f});

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setPosition({w * 0.5f, h * 0.5f});
            node->addChild(bg, 0);

            auto led = makeRectNode(5.f, 9.5f, 4.5f, 5.f, {140, 255, 190});
            node->addChild(led, 1);

            auto lbl = CCLabelBMFont::create(txt, "bigFont.fnt");
            lbl->setScale(0.18f);
            lbl->setPosition({26.5f, h * 0.5f + 0.5f});
            node->addChild(lbl, 1);

            ref = {bg, led, lbl};

            auto btn = CCMenuItemSpriteExtra::create(node, this, cb);
            btn->setPosition({cx, 21.f});
            menu->addChild(btn);
        };

        makeToggleBtn(38.0f, "Glow", menu_selector(AutoDecoPopup::onToggleGlow), m_glowRef);
        makeToggleBtn(85.6f, "Shdw", menu_selector(AutoDecoPopup::onToggleShadow), m_shdwRef);
        makeToggleBtn(133.2f, "BH", menu_selector(AutoDecoPopup::onToggleBH), m_bhRef);
        makeToggleBtn(180.8f, "Fish", menu_selector(AutoDecoPopup::onToggleFish), m_fishRef);
        makeToggleBtn(228.4f, "BG", menu_selector(AutoDecoPopup::onToggleBG), m_bgRef);
        makeToggleBtn(276.0f, "Hide", menu_selector(AutoDecoPopup::onToggleHide), m_hideRef);

        {
            float w = 140.f, h = 26.f;
            auto node = CCNode::create();
            node->setContentSize({w, h});
            node->setAnchorPoint({0.5f, 0.5f});

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setPosition({w * 0.5f, h * 0.5f});
            node->addChild(bg, 0);

            auto lbl = CCLabelBMFont::create("TERAPKAN DECO", "bigFont.fnt");
            lbl->setScale(0.27f);
            lbl->setColor({16, 20, 32});
            lbl->setPosition({w * 0.5f, h * 0.5f + 0.5f});
            node->addChild(lbl, 1);

            m_applyBg = bg;

            auto btn = CCMenuItemSpriteExtra::create(node, this, menu_selector(AutoDecoPopup::onApplyDeco));
            btn->setPosition({382.f, 21.f});
            menu->addChild(btn);
        }

        this->refreshUI();
        return true;
    }

    void drawMiniBlock(
        CCNode* parent, float x, float y, float sz,
        bool hasTop, bool hasBottom, bool hasLeft, bool hasRight,
        bool checker, const DecoTheme& t
    ) {
        float sc = sz / 30.f;
        float bx0 = hasLeft ? -0.4f : 0.f;
        float bx1 = hasRight ? sz + 0.4f : sz;
        float by0 = hasBottom ? -0.4f : 0.f;
        float by1 = hasTop ? sz + 0.4f : sz;

        bool drawSh = m_addShadow || (m_pattern == DecoPattern::Shadow);
        if (drawSh)
            parent->addChild(makeRectNode(x + bx0 + 2.5f, y + by0 - 2.6f, bx1 - bx0, by1 - by0, t.shadow), 4);
        if (m_addGlow) {
            if (!hasTop) parent->addChild(makeRectNode(x + bx0 - 1.f, y + sz - 1.5f, bx1 - bx0 + 2.f, 4.5f, t.accent, 65), 4);
            if (!hasLeft) parent->addChild(makeRectNode(x - 2.5f, y + by0 - 1.f, 4.5f, by1 - by0 + 2.f, t.accent, 55), 4);
            if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.f, y + by0 - 1.f, 4.5f, by1 - by0 + 2.f, t.accent, 55), 4);
        }

        ccColor3B baseC = (m_pattern == DecoPattern::BlackHole) ? ccColor3B{0, 0, 0} : t.block;
        parent->addChild(makeRectNode(x + bx0, y + by0, bx1 - bx0, by1 - by0, baseC), 5);

        switch (m_pattern) {
            case DecoPattern::Lineless: break;
            case DecoPattern::BevelCap:
                if (!hasTop) {
                    parent->addChild(makeRectNode(x + bx0, y + sz - 5.6f * sc, bx1 - bx0, 5.6f * sc, t.trim), 6);
                    parent->addChild(makeRectNode(x + bx0, y + sz - 2.0f * sc, bx1 - bx0, 2.0f * sc, t.accent), 7);
                }
                if (!hasBottom) parent->addChild(makeRectNode(x + bx0, y, bx1 - bx0, 4.2f * sc, t.shadow), 6);
                if (!hasLeft) parent->addChild(makeRectNode(x, y, 2.4f * sc, sz, t.inner), 6);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.4f * sc, y, 2.4f * sc, sz, t.inner), 6);
                break;
            case DecoPattern::Layer3D: {
                float px0 = hasLeft ? bx0 : 4.6f * sc;
                float px1 = hasRight ? bx1 : sz - 4.6f * sc;
                float py0 = hasBottom ? by0 : 4.6f * sc;
                float py1 = hasTop ? by1 : sz - 4.6f * sc;
                parent->addChild(makeRectNode(x + px0, y + py0, px1 - px0, py1 - py0, t.inner), 6);
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.0f * sc, bx1 - bx0, 2.0f * sc, t.accent), 7);
                if (!hasLeft) parent->addChild(makeRectNode(x + 4.6f * sc, y + py0, 2.0f * sc, py1 - py0, t.trim), 7);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 6.6f * sc, y + py0, 2.0f * sc, py1 - py0, t.trim), 7);
                break;
            }
            case DecoPattern::Stripe:
                if (checker) parent->addChild(makeRectNode(x + bx0, y + by0, bx1 - bx0, by1 - by0, t.inner), 6);
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.6f * sc, bx1 - bx0, 2.6f * sc, t.accent), 7);
                if (!hasLeft) parent->addChild(makeRectNode(x, y + by0, 2.2f * sc, by1 - by0, t.trim), 7);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.2f * sc, y + by0, 2.2f * sc, by1 - by0, t.trim), 7);
                break;
            case DecoPattern::Tech:
                parent->addChild(makeRectNode(x + (hasLeft ? bx0 : 3.2f * sc), y + (hasBottom ? by0 : 3.2f * sc), (hasRight ? bx1 : sz - 3.2f * sc) - (hasLeft ? bx0 : 3.2f * sc), (hasTop ? by1 : sz - 3.2f * sc) - (hasBottom ? by0 : 3.2f * sc), t.inner), 6);
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.0f * sc, bx1 - bx0, 2.0f * sc, t.trim), 7);
                if (checker) {
                    parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, 6.8f * sc, 6.8f * sc, 45.f, t.trim), 8);
                    parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, 3.2f * sc, 3.2f * sc, 45.f, t.accent), 9);
                }
                break;
            case DecoPattern::Shadow:
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.2f * sc, bx1 - bx0, 2.2f * sc, t.accent), 7);
                if (!hasLeft) parent->addChild(makeRectNode(x, y + by0, 1.9f * sc, by1 - by0, t.trim), 7);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 1.9f * sc, y + by0, 1.9f * sc, by1 - by0, t.trim), 7);
                break;
            case DecoPattern::BlackHole:
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.4f * sc, bx1 - bx0, 2.4f * sc, t.accent), 7);
                if (!hasLeft) parent->addChild(makeRectNode(x, y + by0, 2.0f * sc, by1 - by0, t.trim), 7);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.0f * sc, y + by0, 2.0f * sc, by1 - by0, t.trim), 7);
                if (checker) {
                    parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, 6.5f * sc, 6.5f * sc, 45.f, t.accent, 110), 7);
                    parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, 3.f * sc, 3.f * sc, 45.f, t.block), 8);
                }
                break;
            case DecoPattern::Anathema:
                parent->addChild(makeRectNode(x + (hasLeft ? bx0 : 4.2f * sc), y + (hasBottom ? by0 : 4.2f * sc), (hasRight ? bx1 : sz - 4.2f * sc) - (hasLeft ? bx0 : 4.2f * sc), (hasTop ? by1 : sz - 4.2f * sc) - (hasBottom ? by0 : 4.2f * sc), t.shadow), 6);
                if (checker) parent->addChild(makeRectNode(x + sz * 0.3f, y + sz * 0.3f, sz * 0.4f, sz * 0.4f, {0, 0, 0}), 7);
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.2f * sc, bx1 - bx0, 2.2f * sc, t.accent), 8);
                break;
            case DecoPattern::Cosmic:
                parent->addChild(makeRectNode(x + (hasLeft ? bx0 : 3.4f * sc), y + (hasBottom ? by0 : 3.4f * sc), (hasRight ? bx1 : sz - 3.4f * sc) - (hasLeft ? bx0 : 3.4f * sc), (hasTop ? by1 : sz - 3.4f * sc) - (hasBottom ? by0 : 3.4f * sc), t.inner), 6);
                parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, sz * 0.85f, 1.5f, 45.f, t.trim), 7);
                parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, sz * 0.85f, 1.5f, -45.f, t.trim), 7);
                parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, 4.2f * sc, 4.2f * sc, 45.f, t.accent), 8);
                break;
            case DecoPattern::Neon:
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 1.8f * sc, bx1 - bx0, 1.8f * sc, t.accent), 8);
                if (!hasBottom) parent->addChild(makeRectNode(x + bx0, y, bx1 - bx0, 1.8f * sc, t.accent), 8);
                if (!hasLeft) parent->addChild(makeRectNode(x, y + by0, 1.8f * sc, by1 - by0, t.accent), 8);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 1.8f * sc, y + by0, 1.8f * sc, by1 - by0, t.accent), 8);
                break;
            case DecoPattern::Fish:
                parent->addChild(makeRotRectNode(x + 7.8f * sc, y + 9.8f * sc, 9.0f * sc, 9.0f * sc, 45.f, t.trim), 6);
                parent->addChild(makeRotRectNode(x + 7.8f * sc, y + 11.5f * sc, 8.4f * sc, 8.4f * sc, 45.f, checker ? t.block : t.inner), 7);
                parent->addChild(makeRotRectNode(x + 22.2f * sc, y + 9.8f * sc, 9.0f * sc, 9.0f * sc, 45.f, t.trim), 6);
                parent->addChild(makeRotRectNode(x + 22.2f * sc, y + 11.5f * sc, 8.4f * sc, 8.4f * sc, 45.f, checker ? t.block : t.inner), 7);
                parent->addChild(makeRotRectNode(x + 15.f * sc, y + 19.5f * sc, 9.0f * sc, 9.0f * sc, 45.f, t.trim), 7);
                parent->addChild(makeRotRectNode(x + 15.f * sc, y + 21.2f * sc, 8.4f * sc, 8.4f * sc, 45.f, checker ? t.inner : t.block), 8);
                if (checker) parent->addChild(makeRotRectNode(x + 15.f * sc, y + 21.2f * sc, 2.2f * sc, 2.2f * sc, 45.f, t.fishAlt), 9);
                if (!hasTop) {
                    parent->addChild(makeRectNode(x + bx0, y + sz - 4.2f * sc, bx1 - bx0, 4.2f * sc, t.trim), 8);
                    parent->addChild(makeRectNode(x + bx0, y + sz - 1.8f * sc, bx1 - bx0, 1.8f * sc, t.accent), 9);
                }
                if (!hasLeft) parent->addChild(makeRectNode(x, y + by0, 2.2f * sc, by1 - by0, t.trim), 8);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.2f * sc, y + by0, 2.2f * sc, by1 - by0, t.trim), 8);
                break;
            case DecoPattern::Reef:
                parent->addChild(makeRectNode(x + (hasLeft ? bx0 : 3.6f * sc), y + (hasBottom ? by0 : 3.6f * sc), (hasRight ? bx1 : sz - 3.6f * sc) - (hasLeft ? bx0 : 3.6f * sc), 14.f * sc, t.inner), 6);
                parent->addChild(makeRotRectNode(x + 10.5f * sc, y + 18.f * sc, 5.0f * sc, 5.0f * sc, 45.f, t.fishAlt), 7);
                parent->addChild(makeRotRectNode(x + 10.5f * sc, y + 18.f * sc, 2.8f * sc, 2.8f * sc, 45.f, t.inner), 8);
                parent->addChild(makeRotRectNode(x + 20.5f * sc, y + 11.5f * sc, 3.0f * sc, 3.0f * sc, 45.f, t.fishAlt), 7);
                if (!hasTop) {
                    parent->addChild(makeRectNode(x + bx0, y + sz - 5.2f * sc, bx1 - bx0, 5.2f * sc, t.trim), 8);
                    parent->addChild(makeRectNode(x + bx0, y + sz - 2.0f * sc, bx1 - bx0, 2.0f * sc, t.accent), 9);
                }
                break;
        }
    }

    void drawMiniSpike(CCNode* parent, float cx, float baseY, float sz, const DecoTheme& t) {
        int strips = 10;
        float dy = sz / static_cast<float>(strips);
        ccColor3B fillC = (m_pattern == DecoPattern::BlackHole) ? ccColor3B{0, 0, 0} : t.block;
        for (int i = 0; i < strips - 1; ++i) {
            float y0 = i * dy;
            float y1 = y0 + dy;
            float frac = static_cast<float>(i) / static_cast<float>(strips);
            float hw = (sz * 0.5f) * ((sz - y1) / sz);
            ccColor3B col = fillC;
            if (m_pattern == DecoPattern::Stripe && (i % 3 == 1)) col = t.inner;
            else if (m_pattern == DecoPattern::Fish && frac >= 0.34f && frac <= 0.52f) col = t.accent;
            else if (m_pattern == DecoPattern::Reef && frac >= 0.64f) col = t.trim;
            parent->addChild(makeRectNode(cx - hw, baseY + y0, hw * 2.f, dy + 0.3f, col), 6);
        }
        bool isLineless = (m_pattern == DecoPattern::Lineless);
        float len = std::sqrt((sz * 0.5f) * (sz * 0.5f) + sz * sz);
        float deg = std::atan2(sz * 0.5f, sz) * kRadToDeg;
        if (m_addGlow) {
            parent->addChild(makeRotRectNode(cx - sz * 0.23f, baseY + sz * 0.48f, 4.4f, len, deg, t.accent, 65), 5);
            parent->addChild(makeRotRectNode(cx + sz * 0.23f, baseY + sz * 0.48f, 4.4f, len, -deg, t.accent, 65), 5);
        }
        ccColor3B leftC = isLineless ? t.block : ((m_pattern == DecoPattern::Fish || m_pattern == DecoPattern::Neon || m_pattern == DecoPattern::BevelCap || m_pattern == DecoPattern::Shadow || m_pattern == DecoPattern::BlackHole) ? t.accent : t.trim);
        parent->addChild(makeRotRectNode(cx - sz * 0.23f, baseY + sz * 0.48f, isLineless ? 1.3f : 1.9f, len * 0.94f, deg, leftC), 7);
        parent->addChild(makeRotRectNode(cx + sz * 0.23f, baseY + sz * 0.48f, isLineless ? 1.3f : 1.9f, len * 0.94f, -deg, isLineless ? t.block : t.trim), 7);
    }

    void drawMiniSlopeRightDesc(CCNode* parent, float x, float y, float sz, const DecoTheme& t) {
        int strips = 10;
        float dy = sz / static_cast<float>(strips);
        ccColor3B fillC = (m_pattern == DecoPattern::BlackHole) ? ccColor3B{0, 0, 0} : t.block;
        for (int i = 0; i < strips - 1; ++i) {
            float y0 = i * dy;
            float y1 = y0 + dy;
            float frac = static_cast<float>(i) / static_cast<float>(strips);
            float sw = sz * ((sz - y1) / sz);
            ccColor3B col = fillC;
            if (m_pattern == DecoPattern::Stripe && (i % 3 == 1)) col = t.inner;
            else if (m_pattern == DecoPattern::Fish && frac >= 0.40f && frac <= 0.56f) col = t.accent;
            parent->addChild(makeRectNode(x, y + y0, sw, dy + 0.3f, col), 5);
        }
        bool isLineless = (m_pattern == DecoPattern::Lineless);
        float len = sz * 1.4142f;
        if (m_addGlow) parent->addChild(makeRotRectNode(x + sz * 0.47f, y + sz * 0.47f, len, 5.2f, 45.f, t.accent, 65), 4);
        parent->addChild(makeRotRectNode(x + sz * 0.47f, y + sz * 0.47f, len * 0.96f, isLineless ? 1.9f : 2.6f, 45.f, isLineless ? t.block : t.trim), 7);
        if (!isLineless) parent->addChild(makeRotRectNode(x + sz * 0.48f, y + sz * 0.49f, len * 0.96f, 1.2f, 45.f, t.accent), 8);
    }

    void drawMiniSpinningSaw(CCNode* parent, float cx, float cy, float radius, const DecoTheme& t) {
        float outerSq = radius * 1.4142f;
        auto sawPivot = CCNode::create();
        sawPivot->setContentSize({0.f, 0.f});
        sawPivot->ignoreAnchorPointForPosition(false);
        sawPivot->setAnchorPoint({0.5f, 0.5f});
        sawPivot->setPosition({cx, cy});
        parent->addChild(sawPivot, 6);

        if (m_addGlow) {
            for (int i = 0; i < 3; ++i)
                sawPivot->addChild(makeRotRectNode(0.f, 0.f, outerSq * 1.2f, outerSq * 1.2f, i * 30.f, t.accent, 55), 0);
        }
        if (m_pattern == DecoPattern::Fish) {
            for (int i = 0; i < 2; ++i) sawPivot->addChild(makeRotRectNode(0.f, 0.f, outerSq, outerSq, i * 45.f, t.fishMain), 1);
            for (int i = 0; i < 2; ++i) sawPivot->addChild(makeRotRectNode(0.f, 0.f, outerSq * 0.80f, outerSq * 0.80f, 22.5f + i * 45.f, t.trim), 2);
            sawPivot->addChild(makeRotRectNode(0.f, 0.f, outerSq * 0.44f, outerSq * 0.44f, 45.f, t.fishAlt), 3);
            sawPivot->addChild(makeRotRectNode(0.f, 0.f, outerSq * 0.22f, outerSq * 0.22f, 45.f, {0, 0, 0}), 4);
        } else {
            int n = (m_pattern == DecoPattern::Tech || m_pattern == DecoPattern::Cosmic) ? 2 : 3;
            float step = 90.f / static_cast<float>(n);
            ccColor3B outerC = (m_pattern == DecoPattern::Lineless) ? t.block : ((m_pattern == DecoPattern::Neon || m_pattern == DecoPattern::Cosmic) ? t.accent : t.trim);
            ccColor3B bodyC = (m_pattern == DecoPattern::BlackHole) ? ccColor3B{0, 0, 0} : t.block;
            for (int i = 0; i < n; ++i) sawPivot->addChild(makeRotRectNode(0.f, 0.f, outerSq, outerSq, i * step, outerC), 1);
            for (int i = 0; i < n; ++i) sawPivot->addChild(makeRotRectNode(0.f, 0.f, outerSq * 0.80f, outerSq * 0.80f, i * step, bodyC), 2);
            sawPivot->addChild(makeRotRectNode(0.f, 0.f, outerSq * 0.24f, outerSq * 0.24f, 45.f, (m_pattern == DecoPattern::Reef) ? t.fishMain : ((m_pattern == DecoPattern::Lineless) ? t.block : t.accent)), 3);
        }
        sawPivot->runAction(CCRepeatForever::create(CCRotateBy::create(2.8f, 360.f)));
    }

    void drawMiniFish(CCNode* parent, float cx, float cy, float size, bool right, int variant, const DecoTheme& t) {
        float u = size / 36.f;
        float d = right ? 1.f : -1.f;
        auto fishRoot = CCNode::create();
        fishRoot->setPosition({cx, cy});
        parent->addChild(fishRoot, 2);

        auto addP = [&](float lx, float ly, float w, float h, float rot, ccColor3B col, int z, GLubyte op = 255) {
            fishRoot->addChild(makeRotRectNode(d * lx, ly, w, h, d * rot, col, op), z);
        };

        if (variant == 1) {
            addP(-23.f * u, 7.f * u, 16.f * u, 7.f * u, -26.f, t.fishMain, 0);
            addP(-25.f * u, 0.f, 18.f * u, 8.f * u, 0.f, t.fishAlt, 1);
            addP(-23.f * u, -7.f * u, 16.f * u, 7.f * u, 26.f, t.fishMain, 0);
            addP(-3.f * u, 11.f * u, 14.f * u, 6.f * u, -16.f, t.fishAlt, 1);
        } else {
            addP(-20.f * u, 4.8f * u, 12.f * u, 5.f * u, -28.f, t.fishMain, 0);
            addP(-20.f * u, -4.8f * u, 12.f * u, 5.f * u, 28.f, t.fishMain, 0);
            addP(-2.f * u, 9.5f * u, 11.f * u, 4.4f * u, -14.f, t.fishAlt, 0);
        }
        addP(0.f, 0.f, 22.f * u, 15.f * u, 0.f, t.fishMain, 2);
        addP(0.f, 6.0f * u, 13.f * u, 5.2f * u, 0.f, t.fishMain, 2);
        addP(0.f, -6.0f * u, 13.f * u, 5.2f * u, 0.f, t.fishMain, 2);
        addP(10.5f * u, 0.f, 10.6f * u, 10.6f * u, 45.f, t.fishMain, 2);
        addP(-10.5f * u, 0.f, 10.6f * u, 10.6f * u, 45.f, t.fishMain, 2);

        if (variant == 0) {
            addP(-0.5f * u, 0.f, 3.8f * u, 15.2f * u, 0.f, t.fishAlt, 3);
            addP(6.8f * u, 0.f, 2.5f * u, 11.8f * u, 0.f, t.fishAlt, 3);
        } else {
            addP(-1.f * u, 0.f, 15.f * u, 2.2f * u, -6.f, t.fishAlt, 3);
        }
        addP(11.f * u, 2.2f * u, 3.8f * u, 3.8f * u, 45.f, t.fishAlt, 4);
        addP(11.7f * u, 2.2f * u, 2.0f * u, 2.0f * u, 45.f, {0, 0, 0}, 5);

        float moveX = right ? 9.f : -9.f;
        fishRoot->runAction(CCRepeatForever::create(
            CCSequence::create(
                CCMoveBy::create(1.9f, {moveX, 3.2f}),
                CCMoveBy::create(1.9f, {-moveX, -3.2f}),
                nullptr
            )
        ));
    }

    void drawMiniBlackHole(CCNode* parent, float cx, float cy, float r, const DecoTheme& t) {
        auto bhRoot = CCNode::create();
        bhRoot->setPosition({cx, cy});
        parent->addChild(bhRoot, 2);

        auto tiltNode = CCNode::create();
        tiltNode->setPosition({0.f, 0.f});
        tiltNode->setRotation(-8.f);
        bhRoot->addChild(tiltNode, 0);

        ccColor3B hotCore = blendColor(t.accent, {255, 255, 255}, 0.78f);

        auto putDisc = [&](float rad, int slices, int z, ccColor3B col, GLubyte op) {
            float halfStep = kPi / (2.f * static_cast<float>(slices));
            float w = 2.f * rad * std::cos(halfStep);
            float h = 2.f * rad * std::sin(halfStep) * 1.05f;
            float stepDeg = 180.f / static_cast<float>(slices);
            for (int i = 0; i < slices; ++i)
                tiltNode->addChild(makeRotRectNode(0.f, 0.f, w, h, i * stepDeg, col, op), z);
        };

        auto putSeg = [&](float rx, float ry, float tRad, float dt, float thick, int z, ccColor3B col, GLubyte op) {
            float px = rx * std::cos(tRad), py = ry * std::sin(tRad);
            float dx = -rx * std::sin(tRad), dy = ry * std::cos(tRad);
            float len = std::hypot(dx, dy) * dt * 1.18f;
            float rot = std::atan2(-dy, dx) * kRadToDeg;
            tiltNode->addChild(makeRotRectNode(px, py, len, thick, rot, col, op), z);
        };

        putDisc(r * 1.85f, 8, 0, t.accent, 34);
        putDisc(r * 1.40f, 10, 1, t.trim, 58);

        const int ringSegs = 20;
        const float ringDt = (2.f * kPi) / static_cast<float>(ringSegs);
        for (int i = 0; i < ringSegs; ++i) {
            float ang = i * ringDt;
            putSeg(r * 1.02f, r * 1.16f, ang, ringDt, r * 0.24f, 3, t.trim, 120);
            putSeg(r * 0.94f, r * 1.07f, ang, ringDt, r * 0.08f, 4, hotCore, 235);
        }

        const int diskSegs = 24;
        const float diskDt = (2.f * kPi) / static_cast<float>(diskSegs);
        for (int i = 0; i < diskSegs; ++i) {
            float ang = (static_cast<float>(i) + 0.5f) * diskDt;
            bool front = (std::sin(ang) < 0.f);
            float ds = front ? 1.15f : 0.90f;
            putSeg(r * 2.55f, r * 0.42f, ang, diskDt, r * 0.36f * ds, front ? 7 : 2, t.trim, 110);
            putSeg(r * 2.15f, r * 0.31f, ang, diskDt, r * 0.14f * ds, front ? 8 : 2, t.accent, 210);
            putSeg(r * 1.96f, r * 0.26f, ang, diskDt, r * 0.06f * ds, front ? 9 : 2, hotCore, 245);
        }

        putDisc(r * 0.80f, 12, 5, {0, 0, 0}, 255);
        for (int i = 0; i < ringSegs; ++i) {
            float ang = i * ringDt;
            putSeg(r * 0.82f, r * 0.84f, ang, ringDt, r * 0.04f, 6, hotCore, 240);
        }

        bhRoot->runAction(CCRepeatForever::create(
            CCSequence::create(CCMoveBy::create(1.8f, {0.f, 3.5f}), CCMoveBy::create(1.8f, {0.f, -3.5f}), nullptr)
        ));
    }

    void refreshUI() {
        const auto& theme = kThemes[m_themeIdx];
        int patIdx = static_cast<int>(m_pattern);
        bool spawnFish = m_addFish || (m_pattern == DecoPattern::Fish) || (m_pattern == DecoPattern::Reef);
        bool spawnBH = m_addBlackHole || (m_pattern == DecoPattern::BlackHole);
        bool isAquatic = theme.isAquatic || spawnFish;

        if (m_accentLine) m_accentLine->setColor(theme.accent);
        if (m_applyBg) m_applyBg->setColor(theme.accent);

        for (int i = 0; i < 12; ++i) {
            bool active = (i == patIdx);
            m_patternBorders[i]->setColor(active ? theme.accent : ccColor3B{52, 58, 84});
            m_patternBgs[i]->setColor(active ? blendColor({28, 31, 48}, theme.trim, 0.36f) : ccColor3B{28, 31, 48});
        }
        for (int i = 0; i < 16; ++i) {
            bool active = (i == m_themeIdx);
            m_themeBorders[i]->setColor(active ? (kThemes[i].isAquatic ? kThemes[i].fishMain : kThemes[i].accent) : ccColor3B{52, 58, 84});
        }

        auto styleToggle = [](ToggleRefs& r, bool on, ccColor3B onBg, ccColor3B ledOn) {
            r.bg->setColor(on ? onBg : ccColor3B{40, 44, 60});
            r.led->setColor(on ? ledOn : ccColor3B{96, 102, 124});
            r.lbl->setColor(on ? ccColor3B{245, 248, 255} : ccColor3B{150, 158, 180});
        };
        styleToggle(m_glowRef, m_addGlow, {82, 54, 138}, {210, 168, 255});
        styleToggle(m_shdwRef, m_addShadow, {58, 66, 102}, {178, 194, 245});
        styleToggle(m_bhRef, m_addBlackHole, {68, 38, 124}, {198, 148, 255});
        styleToggle(m_fishRef, m_addFish, {28, 92, 118}, {112, 242, 255});
        styleToggle(m_bgRef, m_applyBG, {34, 98, 76}, {116, 245, 196});
        styleToggle(m_hideRef, m_hideOri, {42, 82, 136}, {132, 206, 255});

        m_previewThemeLbl->setString(theme.fullName);
        m_previewPatternLbl->setString(kPatternFull[patIdx]);

        m_previewCanvas->removeAllChildren();
        for (int i = 0; i < 6; ++i) {
            float bh = 122.f / 6.f;
            m_previewCanvas->addChild(makeRectNode(0.f, i * bh, 122.f, bh + 1.f, blendColor(theme.bg, theme.bgTop, i / 5.f)), 0);
        }
        if (isAquatic) {
            m_previewCanvas->addChild(makeRotRectNode(30.f, 70.f, 15.f, 130.f, 14.f, theme.fishAlt, 28), 1);
            m_previewCanvas->addChild(makeRotRectNode(86.f, 70.f, 12.f, 130.f, 9.f, theme.fishAlt, 22), 1);
            m_previewCanvas->addChild(makeRotRectNode(102.f, 32.f, 5.f, 28.f, 6.f, blendColor(theme.bg, theme.bgTop, 0.25f)), 1);
            m_previewCanvas->addChild(makeRotRectNode(108.f, 28.f, 4.f, 20.f, -8.f, blendColor(theme.bg, theme.bgTop, 0.35f)), 1);
            m_previewCanvas->addChild(makeRotRectNode(48.f, 102.f, 2.8f, 2.8f, 45.f, theme.fishAlt, 190), 1);
            m_previewCanvas->addChild(makeRotRectNode(54.f, 110.f, 2.0f, 2.0f, 45.f, theme.fishAlt, 170), 1);
        } else if (theme.isDark) {
            m_previewCanvas->addChild(makeRotRectNode(24.f, 100.f, 2.5f, 2.5f, 45.f, theme.accent, 180), 1);
            m_previewCanvas->addChild(makeRotRectNode(62.f, 108.f, 2.f, 2.f, 45.f, {255, 255, 255}, 150), 1);
            m_previewCanvas->addChild(makeRotRectNode(74.f, 74.f, 84.f, 10.f, -24.f, theme.accent, 34), 1);
        } else {
            m_previewCanvas->addChild(makeRotRectNode(32.f, 68.f, 16.f, 120.f, 18.f, {255, 255, 255}, 24), 1);
            m_previewCanvas->addChild(makeRectNode(0.f, 19.f, 122.f, 14.f, blendColor(theme.bg, theme.bgTop, 0.25f)), 1);
        }

        if (spawnBH) {
            drawMiniBlackHole(m_previewCanvas, 58.f, 88.f, 12.f, theme);
        }
        if (spawnFish) {
            drawMiniFish(m_previewCanvas, 48.f, spawnBH ? 62.f : 86.f, 22.f, true, 0, theme);
            drawMiniFish(m_previewCanvas, 78.f, spawnBH ? 104.f : 102.f, 17.f, false, 1, theme);
        }

        m_previewCanvas->addChild(makeRectNode(0.f, 0.f, 122.f, 8.f, theme.ground2), 3);
        m_previewCanvas->addChild(makeRectNode(0.f, 8.f, 122.f, 10.f, theme.ground1), 3);
        m_previewCanvas->addChild(makeRectNode(0.f, 18.f, 122.f, 1.5f, theme.line), 4);

        const float sz = 20.f;
        drawMiniBlock(m_previewCanvas, 8.f, 19.5f, sz, true, true, false, true, true, theme);
        drawMiniBlock(m_previewCanvas, 8.f, 39.5f, sz, false, true, false, false, false, theme);
        drawMiniBlock(m_previewCanvas, 28.f, 19.5f, sz, false, true, true, true, false, theme);
        drawMiniSlopeRightDesc(m_previewCanvas, 48.f, 19.5f, sz, theme);
        drawMiniSpike(m_previewCanvas, 18.f, 59.5f, 17.f, theme);
        drawMiniSpike(m_previewCanvas, 84.f, 19.5f, 17.f, theme);
        drawMiniSpinningSaw(m_previewCanvas, 96.f, 76.f, 14.f, theme);
    }

    void onSelectPattern(CCObject* sender) {
        m_pattern = static_cast<DecoPattern>(std::clamp(sender->getTag(), 0, 11));
        this->refreshUI();
    }
    void onSelectTheme(CCObject* sender) {
        m_themeIdx = std::clamp(sender->getTag(), 0, 15);
        this->refreshUI();
    }
    void onToggleGlow(CCObject*) { m_addGlow = !m_addGlow; this->refreshUI(); }
    void onToggleShadow(CCObject*) { m_addShadow = !m_addShadow; this->refreshUI(); }
    void onToggleBH(CCObject*) { m_addBlackHole = !m_addBlackHole; this->refreshUI(); }
    void onToggleFish(CCObject*) { m_addFish = !m_addFish; this->refreshUI(); }
    void onToggleBG(CCObject*) { m_applyBG = !m_applyBG; this->refreshUI(); }
    void onToggleHide(CCObject*) { m_hideOri = !m_hideOri; this->refreshUI(); }

    void onApplyDeco(CCObject*) {
        if (!m_editorUI || !m_editorUI->m_editorLayer) return;

        auto selected = m_editorUI->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Vox Auto Deco", "Seleksi dulu blok, spike, saw, atau slope yang mau didekorasi!", "OK")->show();
            return;
        }

        DecoCounts counts;
        std::string decoStr = buildAutoDecoString(
            selected, m_pattern, m_themeIdx, m_editorUI->m_editorLayer,
            m_applyBG, m_addGlow, m_addShadow, m_addBlackHole, m_addFish, m_hideOri, counts
        );

        if (!decoStr.empty()) {
            m_editorUI->deselectAll();
            m_editorUI->pasteObjects(decoStr, false, false);

            std::string summary;
            auto pushPart = [&](int n, const char* label) {
                if (n <= 0) return;
                if (!summary.empty()) summary += " | ";
                summary += fmt::format("{} {}", n, label);
            };
            pushPart(counts.blocks, "blok");
            pushPart(counts.spikes, "spike");
            pushPart(counts.saws, "saw");
            pushPart(counts.slopes, "slope");
            if (counts.fish > 0) pushPart(counts.fish, "ikan");
            if (counts.blackHoles > 0) pushPart(counts.blackHoles, "BH");
            if (counts.builtBG) summary += summary.empty() ? "BG diupdate" : " | BG";

            Notification::create(summary, NotificationIcon::Success)->show();
        } else {
            FLAlertLayer::create("Vox Auto Deco", "Objek yang dipilih belum termasuk blok, spike, saw, atau slope.", "OK")->show();
        }
        this->onClose(nullptr);
    }

public:
    static AutoDecoPopup* create(EditorUI* editorUI) {
        auto ret = new AutoDecoPopup();
        if (ret && ret->init(editorUI)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(VoxEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        if (auto menu = this->getChildByID("editor-buttons-menu")) {
            auto node = makeRoundedPanel(52.f, 24.f, {38, 24, 68}, 245, {178, 128, 255}, 255, 1.5f);
            auto lbl = CCLabelBMFont::create("DECO", "bigFont.fnt");
            lbl->setScale(0.32f);
            lbl->setColor({236, 224, 255});
            lbl->setPosition({26.f, 12.5f});
            node->addChild(lbl, 2);

            auto btn = CCMenuItemSpriteExtra::create(
                node,
                this,
                menu_selector(VoxEditorUI::onOpenAutoDeco)
            );
            btn->setID("vox-auto-deco-btn"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onOpenAutoDeco(CCObject*) {
        AutoDecoPopup::create(this)->show();
    }
};
