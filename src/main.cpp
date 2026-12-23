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
    Neon = 9
};

struct DecoTheme {
    const char* shortName;
    const char* fullName;
    bool isDark;
    ccColor3B bgTop;   // Atas langit / zenith
    ccColor3B bg;      // Horizon / bawah (1000)
    ccColor3B ground1; // Ground utama (1001)
    ccColor3B ground2; // Ground bawah (1009)
    ccColor3B line;    // Garis ground (1002)
    ccColor3B block;   // Col 1: Base block
    ccColor3B inner;   // Col 2: Panel dalam / variasi
    ccColor3B trim;    // Col 3: Outline / bevel / ring
    ccColor3B accent;  // Col 4: Highlight / inti cerah
    ccColor3B shadow;  // Col 5: Drop shadow / AO gelap
};

static const std::array<DecoTheme, 12> kThemes = {{
    {"Sky", "Sky Flat", false,
        {56, 134, 168}, {86, 166, 194}, {26, 108, 194}, {22, 68, 165}, {22, 68, 165},
        {26, 108, 194}, {20, 84, 158}, {64, 152, 228}, {148, 224, 255}, {14, 54, 120}},
    {"Mint", "Ice Mint", false,
        {54, 146, 144}, {94, 188, 180}, {30, 111, 120}, {21, 82, 92}, {21, 82, 92},
        {35, 133, 138}, {26, 104, 110}, {88, 200, 196}, {192, 250, 242}, {16, 66, 74}},
    {"Void", "Void Violet", true,
        {10, 6, 20}, {30, 16, 56}, {18, 10, 33}, {10, 5, 18}, {88, 48, 148},
        {38, 20, 66}, {24, 12, 46}, {122, 74, 202}, {208, 166, 255}, {10, 4, 20}},
    {"Coral", "Sunset Coral", false,
        {178, 88, 96}, {228, 142, 118}, {122, 50, 72}, {84, 30, 50}, {84, 30, 50},
        {156, 65, 84}, {124, 46, 64}, {244, 144, 124}, {255, 218, 194}, {72, 24, 40}},
    {"Rose", "Rose Noir", true,
        {24, 10, 18}, {68, 28, 48}, {36, 16, 28}, {22, 8, 17}, {152, 54, 92},
        {86, 30, 58}, {58, 18, 38}, {212, 82, 128}, {255, 162, 194}, {24, 8, 18}},
    {"Cosmic", "Cosmic Indigo", true,
        {8, 12, 30}, {26, 38, 84}, {13, 19, 42}, {7, 10, 24}, {62, 108, 214},
        {28, 44, 90}, {18, 28, 62}, {78, 130, 244}, {126, 238, 255}, {8, 12, 30}},
    {"Crimsn", "Anathema Dark", true,
        {12, 6, 9}, {36, 16, 22}, {18, 10, 14}, {9, 4, 6}, {138, 26, 48},
        {42, 20, 28}, {26, 12, 18}, {168, 34, 60}, {242, 88, 112}, {10, 4, 7}},
    {"Slate", "Clean Slate", true,
        {28, 34, 44}, {62, 72, 90}, {36, 43, 55}, {24, 30, 38}, {96, 112, 138},
        {44, 52, 68}, {32, 38, 50}, {116, 132, 160}, {220, 232, 248}, {18, 22, 30}},
    {"BHole", "Singularity", true,
        {4, 3, 10}, {16, 10, 32}, {8, 6, 16}, {3, 2, 8}, {118, 82, 208},
        {14, 10, 22}, {8, 6, 14}, {148, 104, 246}, {240, 234, 255}, {3, 2, 8}},
    {"Cyber", "Cyber Cyan", true,
        {6, 16, 22}, {14, 46, 56}, {10, 26, 34}, {5, 14, 20}, {36, 186, 204},
        {16, 44, 54}, {10, 28, 36}, {46, 212, 222}, {184, 255, 255}, {6, 18, 24}},
    {"Gold", "Obsidian Gold", true,
        {12, 10, 10}, {38, 28, 20}, {20, 16, 14}, {10, 8, 8}, {186, 134, 54},
        {30, 24, 20}, {20, 16, 14}, {214, 158, 66}, {255, 228, 150}, {10, 8, 8}},
    {"Sakura", "Sakura Dusk", false,
        {118, 72, 112}, {214, 136, 162}, {92, 46, 78}, {64, 28, 56}, {184, 96, 134},
        {128, 62, 96}, {98, 44, 74}, {238, 138, 174}, {255, 220, 234}, {54, 24, 46}}
}};

static const std::array<const char*, 10> kPatternShort = {{
    "Lineless", "Bevel", "Layer3D", "Stripe", "Tech",
    "Shadow", "B.Hole", "Anathema", "Cosmic", "Neon"
}};

static const std::array<const char*, 10> kPatternFull = {{
    "Lineless Flat", "Bevel Top Trim", "Layered 3D Panel",
    "Clean Stripe", "Tech Perimeter", "Floating Shadow",
    "Blackhole Deco", "Anathema Window", "Cosmic Cyclone", "Clean Void Rim"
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
            gd::string gs = obj->getSaveString(editorLayer);
            int g = parseMaxGroupInSaveStr(gs.c_str());
            if (g > maxUsed) maxUsed = g;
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
    // 2 lapis blending halus (tanpa objek glow rawan salah ID)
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

    bool isDarkCore = (pattern == DecoPattern::BlackHole || pattern == DecoPattern::Neon || pattern == DecoPattern::Anathema);
    for (int i = 0; i < strips - 1; ++i) {
        float y0 = -hh + i * dy;
        float y1 = y0 + dy;
        float shw = hw * ((hh - y1) / h);
        int col = isDarkCore && pattern == DecoPattern::BlackHole ? 11 : 1;
        if (pattern == DecoPattern::Stripe && (i % 3 == 1)) col = 2;
        if (pattern == DecoPattern::Cosmic && (i % 4 == 2)) col = 2;
        out += makeOrientedRect(tr, 0.f, (y0 + y1) * 0.5f, shw * 2.f + 0.15f, dy + 0.3f, 0.f, 3, 24, col);
    }

    if (pattern == DecoPattern::Layer3D || pattern == DecoPattern::Tech || pattern == DecoPattern::Anathema || pattern == DecoPattern::Cosmic) {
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

    int leftCol = isLineless ? 1 : ((pattern == DecoPattern::BevelCap || pattern == DecoPattern::Shadow || pattern == DecoPattern::Neon || pattern == DecoPattern::BlackHole) ? 4 : 3);
    int rightCol = isLineless ? 1 : (pattern == DecoPattern::Neon ? 4 : 3);

    if (drawGlow) {
        float gThick = isLineless ? 4.2f : 5.4f;
        out += makeOrientedRect(tr, lcx, lcy, gThick * 1.7f, useLen + 3.f, edgeDeg, 3, 22, 6);
        out += makeOrientedRect(tr, -lcx, lcy, gThick * 1.7f, useLen + 3.f, -edgeDeg, 3, 22, 6);
        out += makeOrientedRect(tr, 0.f, hh - 0.5f, 8.f, 8.f, 45.f, 3, 23, 7);
    }

    out += makeOrientedRect(tr, lcx, lcy, beamT, useLen, edgeDeg, 3, 26, leftCol);
    out += makeOrientedRect(tr, -lcx, lcy, beamT, useLen, -edgeDeg, 3, 26, rightCol);
    out += makeOrientedRect(tr, 0.f, hh - 1.15f, std::min(1.35f, beamT * 0.72f), 2.4f, 0.f, 3, 27, leftCol);

    if (!isLineless) {
        int baseCol = (pattern == DecoPattern::BevelCap || pattern == DecoPattern::Anathema) ? 5 : 3;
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
        float xHyp = -hw + w * ((y1 + hh) / h);
        float sw = hw - xHyp;
        int col = fillCol;
        if ((pattern == DecoPattern::Stripe || pattern == DecoPattern::Cosmic) && (i % 3 == 1)) col = 2;
        out += makeOrientedRect(tr, (xHyp + hw) * 0.5f, (y0 + y1) * 0.5f, sw + 0.25f, dy + 0.3f, 0.f, 3, 20, col);
    }

    if (pattern == DecoPattern::Layer3D || pattern == DecoPattern::Tech || pattern == DecoPattern::Anathema || pattern == DecoPattern::Cosmic) {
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

    out += makeOrientedRect(tr, bcx, bcy, useLen, beamT, hypDeg, 3, 22, isLineless ? 1 : (pattern == DecoPattern::BlackHole ? 3 : 3));

    if (!isLineless) {
        float hiT = 1.6f;
        float hcx = -hw + ux * tMid + nx * (hiT * 0.5f);
        float hcy = -hh + uy * tMid + ny * (hiT * 0.5f);
        out += makeOrientedRect(tr, hcx, hcy, useLen, hiT, hypDeg, 3, 23, 4);

        int botCol = (pattern == DecoPattern::BevelCap || pattern == DecoPattern::Anathema) ? 5 : 3;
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

    // Static shadow (tetap di belakang, nggak ikut muter aneh)
    if (drawShadow) {
        for (int i = 0; i < 3; ++i) {
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 30.f, 1, 5, 5, 4.0f, -4.5f, "99");
        }
    }

    // Soft glow halo (muter lembut bareng gigi saw)
    if (drawGlow) {
        for (int i = 0; i < 3; ++i) {
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 1.18f, outerSq * 1.18f, i * 30.f, 3, 21, 6, 0.f, 0.f, gp);
        }
        for (int i = 0; i < 2; ++i) {
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 1.08f, outerSq * 1.08f, i * 45.f, 3, 22, 7, 0.f, 0.f, gp);
        }
    }

    // Saw geometry
    if (pattern == DecoPattern::Lineless) {
        for (int i = 0; i < 3; ++i)
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 30.f, 3, 24, 1, 0.f, 0.f, gp);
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

    // Center pivot hub (1 objek unik di centerG agar rotasi sempurna di tengah!)
    int hubCol = (pattern == DecoPattern::Lineless) ? 1 : (pattern == DecoPattern::BlackHole ? 11 : 4);
    out += makeOrientedRect(tr, 0.f, 0.f, std::max(3.f, outerSq * 0.20f), std::max(3.f, outerSq * 0.20f), 45.f, 3, 28, hubCol, 0.f, 0.f, grpPivot.c_str());

    // Auto Rotate Trigger: aktif sebelum saw masuk layar, selang-seling CW/CCW
    float trigX = std::max(0.f, tr.cx - 350.f);
    int spins = (sawIdx % 2 == 0) ? 180 : -180; // ~216 deg/sec selama 300s
    out += makeRotateTrigger(trigX, tr.cy + 12.f, targetG, centerG, spins, 300.f);
}

static void appendBlackHole(
    std::string& out, float cx, float cy, float radius,
    GroupAllocator& ga, float trigXBase
) {
    int moveG = ga.alloc();
    int outerTarget = ga.alloc();
    int outerCenter = ga.alloc();
    int innerTarget = ga.alloc();
    int innerCenter = ga.alloc();

    std::string gMoveOnly = fmt::format("99.{}", moveG);
    std::string gOuter = fmt::format("99.{}.{}", moveG, outerTarget);
    std::string gOuterPivot = fmt::format("99.{}.{}.{}", moveG, outerTarget, outerCenter);
    std::string gInner = fmt::format("99.{}.{}", moveG, innerTarget);
    std::string gInnerPivot = fmt::format("99.{}.{}.{}", moveG, innerTarget, innerCenter);

    // 1. Soft atmospheric outer aura (ikut drift)
    for (int i = 0; i < 2; ++i)
        out += makeWorldRect(cx, cy, radius * 2.55f, radius * 2.55f, i * 45.f, -3, -50, 10, gMoveOnly.c_str());
    for (int i = 0; i < 3; ++i)
        out += makeWorldRect(cx, cy, radius * 1.95f, radius * 1.95f, i * 30.f, -3, -48, 6, gMoveOnly.c_str());

    // Subtle horizontal gravitational lensing glow bar
    out += makeWorldRect(cx, cy, radius * 3.1f, radius * 0.14f, -12.f, -3, -47, 10, gMoveOnly.c_str());
    out += makeWorldRect(cx, cy, radius * 2.3f, radius * 0.05f, -12.f, -3, -46, 7, gMoveOnly.c_str());

    // 2. Outer accretion ring + orbiting debris shards (muter pelan CW)
    for (int i = 0; i < 8; ++i) {
        float ang = i * 45.f;
        float rad = ang * kDegToRad;
        float dist = radius * (1.28f + ((i & 1) ? 0.16f : 0.f));
        float px = cx + std::cos(rad) * dist;
        float py = cy + std::sin(rad) * dist;
        float sz = radius * ((i & 1) ? 0.12f : 0.18f);
        out += makeWorldRect(px, py, sz * 1.9f, sz * 0.42f, ang + 90.f, -3, -42, (i & 1) ? 4 : 3, gOuter.c_str());
        out += makeWorldRect(px, py, sz * 2.5f, sz * 0.85f, ang + 90.f, -3, -43, 6, gOuter.c_str());
    }
    for (int i = 0; i < 3; ++i) {
        out += makeWorldRect(cx, cy, radius * 1.56f, radius * 1.56f, i * 30.f, -3, -44, 10, gOuter.c_str());
    }
    // Pivot outer
    out += makeWorldRect(cx, cy, 4.f, 4.f, 0.f, -3, -45, 11, gOuterPivot.c_str());

    // 3. Inner counter-rotating vortex blades (muter cepat CCW)
    for (int i = 0; i < 4; ++i) {
        float ang = i * 45.f;
        out += makeWorldRect(cx, cy, radius * 1.38f, radius * 0.16f, ang, -3, -34, (i & 1) ? 7 : 3, gInner.c_str());
    }
    for (int i = 0; i < 3; ++i) {
        out += makeWorldRect(cx, cy, radius * 1.06f, radius * 1.06f, i * 30.f, -3, -32, 7, gInner.c_str());
    }
    // Pivot inner
    out += makeWorldRect(cx, cy, 4.f, 4.f, 45.f, -3, -35, 11, gInnerPivot.c_str());

    // 4. Crisp Photon Eclipse Ring + Pitch-Black Event Horizon Core
    for (int i = 0; i < 3; ++i) {
        out += makeWorldRect(cx, cy, radius * 0.86f, radius * 0.86f, i * 30.f, -3, -26, 4, gMoveOnly.c_str());
    }
    for (int i = 0; i < 3; ++i) {
        out += makeWorldRect(cx, cy, radius * 0.78f, radius * 0.78f, i * 30.f, -3, -22, 11, gMoveOnly.c_str());
    }

    // Triggers: 2 Rotate (berlawanan) + 1 Move drift melayang halus
    float tx = std::max(0.f, trigXBase);
    out += makeRotateTrigger(tx, cy + 40.f, outerTarget, outerCenter, 54, 300.f);
    out += makeRotateTrigger(tx, cy + 68.f, innerTarget, innerCenter, -125, 300.f);
    out += makeMoveTrigger(tx, cy + 96.f, moveG, 0.f, 26.f, 6.5f, 1);
}

static void appendAccurateBackground(
    std::string& out, const DecoTheme& theme,
    float minX, float maxX, float minY, float maxY
) {
    float bgX0 = minX - 520.f;
    float bgX1 = maxX + 520.f;
    float bgW = bgX1 - bgX0;
    float bgCX = (bgX0 + bgX1) * 0.5f;

    float bgY0 = (minY < 0.f) ? (minY - 180.f) : 0.f;
    float bgY1 = std::max(380.f, maxY + 340.f);
    float bgH = bgY1 - bgY0;

    // 6-band smooth gradient (Channels: 1000 bottom horizon -> 12..16 zenith)
    const int bands = 6;
    const int bandCh[6] = {1000, 12, 13, 14, 15, 16};
    float bandH = bgH / static_cast<float>(bands);
    for (int i = 0; i < bands; ++i) {
        float by = bgY0 + (i + 0.5f) * bandH;
        out += makeWorldRect(bgCX, by, bgW, bandH + 2.0f, 0.f, -3, -90 + i, bandCh[i]);
    }

    // Subtle horizon atmosphere matching light vs dark theme
    int spanCount = std::clamp(static_cast<int>(std::ceil(bgW / 240.f)), 4, 14);
    float stepX = bgW / static_cast<float>(spanCount);

    if (theme.isDark) {
        // Distant muted monolith pillars & diagonal nebula streaks + crisp stars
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
            // Minimal geometric star dots
            float stx = px + ((i * 53) % 110) - 55.f;
            float sty = bgY0 + bgH * 0.42f + ((i * 89) % 145);
            float sts = (i % 3 == 0) ? 4.2f : 2.6f;
            out += makeWorldRect(stx, sty, sts, sts, 45.f, -3, -64, 7);
        }
    } else {
        // Clean flat modern sky: soft sunbeams + flat stepped horizon silhouette (persis referensi bersih!)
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
    bool builtBG = false;
};

static std::string buildAutoDecoString(
    CCArray* selectedObjs, DecoPattern pattern, int themeIdx,
    LevelEditorLayer* editorLayer,
    bool applyBG, bool addGlow, bool addShadow, bool addBlackHole, bool hideOri,
    DecoCounts& counts
) {
    counts = {};
    const auto& theme = kThemes[std::clamp(themeIdx, 0, static_cast<int>(kThemes.size()) - 1)];

    std::string result;
    result.reserve(16384);

    // Helper: set channel in editor memory AND emit Color Trigger 899 agar permanen
    int colorTrigIdx = 0;
    auto pushColorChannel = [&](int ch, ccColor3B col, bool blending, float opacity = 1.f) {
        setChannelColor(editorLayer, ch, col, blending, opacity);
        result += makeColorTrigger(0.f, 380.f + (colorTrigIdx++ * 18.f), ch, col, blending, opacity);
    };

    if (applyBG && editorLayer) {
        ccColor3B glowOuter = blendColor(theme.accent, theme.trim, 0.35f);
        ccColor3B glowInner = blendColor(theme.accent, {255, 255, 255}, 0.35f);
        ccColor3B bgEnergy = theme.isDark
            ? blendColor(theme.accent, theme.trim, 0.45f)
            : ccColor3B{255, 255, 255};

        pushColorChannel(1, theme.block, false, 1.f);
        pushColorChannel(2, theme.inner, false, 1.f);
        pushColorChannel(3, theme.trim, false, 1.f);
        pushColorChannel(4, theme.accent, false, 1.f);
        pushColorChannel(5, theme.shadow, false, 1.f);
        pushColorChannel(6, glowOuter, true, theme.isDark ? 0.16f : 0.11f);   // Outer glow blending
        pushColorChannel(7, glowInner, true, theme.isDark ? 0.34f : 0.22f);   // Inner hot glow
        pushColorChannel(10, bgEnergy, true, theme.isDark ? 0.13f : 0.08f);   // BG nebula/rays/BH aura
        pushColorChannel(11, {0, 0, 0}, false, 1.f);                          // Event horizon pitch black

        // Gradient sky bands (1000 bottom horizon -> 12..16 top zenith)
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

    // 1. Accurate layered atmospheric background covering default GD squares
    if (applyBG) {
        appendAccurateBackground(result, theme, minX, maxX, minY, maxY);
        counts.builtBG = true;
    }

    // 2. Moving Black Hole centerpiece(s)
    bool spawnBH = addBlackHole || (pattern == DecoPattern::BlackHole);
    if (spawnBH) {
        float spanW = maxX - minX;
        int bhCount = (spanW < 650.f) ? 1 : ((spanW < 1300.f) ? 2 : 3);
        float centerY = std::max(150.f, (minY + maxY) * 0.5f + 45.f);
        float radius = (bhCount == 1) ? 72.f : 64.f;
        for (int i = 0; i < bhCount; ++i) {
            float t = (bhCount == 1) ? 0.5f : (static_cast<float>(i) + 0.5f) / static_cast<float>(bhCount);
            float bhX = minX + spanW * t;
            float bhY = centerY + ((i & 1) ? -22.f : 18.f);
            appendBlackHole(result, bhX, bhY, radius, ga, bhX - 420.f);
        }
        counts.blackHoles = bhCount;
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

    // 3. Blocks (Auto-Tile + Glow + Hide Original!)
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

        // Glow rim luar (hanya di sisi terekspos, super hemat & bersih)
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
            case DecoPattern::BlackHole: {
                // Dark void core + swirling photon edge + subtle orbit dots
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
            }
            case DecoPattern::Anathema: {
                // Multi-layered dark plate + recessed "open window" + crimson/accent edge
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
                // Diagonal geometric plate + electric diamond core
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
            case DecoPattern::Neon: {
                // Clean matte void core + razor double outline + corner L-brackets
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

    // 4. Slopes
    for (auto* obj : slopes) {
        CCPoint pos = obj->getPosition();
        CCSize sz = extractSize(obj);
        ObjTransform tr{pos.x, pos.y, obj->getRotation(), obj->isFlipX(), obj->isFlipY()};
        appendSlopeDeco(result, tr, sz.width, sz.height, pattern, drawShadow, addGlow);
        if (hideOri) hideOriginalObject(obj);
    }

    // 5. Spikes
    for (auto* obj : spikes) {
        CCPoint pos = obj->getPosition();
        CCSize sz = extractSize(obj);
        ObjTransform tr{pos.x, pos.y, obj->getRotation(), obj->isFlipX(), obj->isFlipY()};
        appendSpikeDeco(result, tr, sz.width, sz.height, pattern, drawShadow, addGlow);
        if (hideOri) hideOriginalObject(obj);
    }

    // 6. Spinning Saws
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
    DecoPattern m_pattern = DecoPattern::Lineless;
    int m_themeIdx = 0;
    bool m_applyBG = true;
    bool m_addGlow = true;
    bool m_addShadow = false;
    bool m_addBlackHole = true;
    bool m_hideOri = true;

    std::array<CCScale9Sprite*, 10> m_patternBorders{};
    std::array<CCScale9Sprite*, 10> m_patternBgs{};
    std::array<CCScale9Sprite*, 12> m_themeBorders{};

    CCNode* m_previewCanvas = nullptr;
    CCLayerColor* m_accentLine = nullptr;
    CCScale9Sprite* m_applyBg = nullptr;
    CCLabelBMFont* m_previewThemeLbl = nullptr;
    CCLabelBMFont* m_previewPatternLbl = nullptr;

    CCLabelBMFont* m_glowLbl = nullptr;
    CCScale9Sprite* m_glowBg = nullptr;
    CCLabelBMFont* m_shdwLbl = nullptr;
    CCScale9Sprite* m_shdwBg = nullptr;
    CCLabelBMFont* m_bhLbl = nullptr;
    CCScale9Sprite* m_bhBg = nullptr;
    CCLabelBMFont* m_bgLbl = nullptr;
    CCScale9Sprite* m_bgBg = nullptr;
    CCLabelBMFont* m_hideLbl = nullptr;
    CCScale9Sprite* m_hideBg = nullptr;

    bool init(EditorUI* editorUI) {
        if (!Popup::init(468.f, 276.f)) return false;
        m_editorUI = editorUI;

        if (m_bgSprite) {
            m_bgSprite->setColor({18, 20, 32});
        }
        this->setTitle("Vox Auto Deco v5");

        auto size = m_mainLayer->getContentSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu, 10);

        auto sub = CCLabelBMFont::create("Blok • Spike • Saw Mutar • Slope • Glow • Black Hole • BG", "chatFont.fnt");
        sub->setScale(0.46f);
        sub->setColor({166, 178, 212});
        sub->setPosition({size.width * 0.5f, 238.f});
        m_mainLayer->addChild(sub);

        m_accentLine = makeRectNode(16.f, 228.f, 436.f, 1.5f, kThemes[0].accent, 215);
        m_mainLayer->addChild(m_accentLine);

        auto lblPat = CCLabelBMFont::create("DESAIN (10)", "bigFont.fnt");
        lblPat->setScale(0.25f);
        lblPat->setAnchorPoint({0.f, 0.5f});
        lblPat->setColor({195, 206, 232});
        lblPat->setPosition({16.f, 215.f});
        m_mainLayer->addChild(lblPat);

        // 2x5 Pattern grid
        const float patXs[5] = {42.5f, 100.25f, 158.f, 215.75f, 273.5f};
        const float patYs[2] = {194.f, 165.f};
        for (int i = 0; i < 10; ++i) {
            float w = 53.f, h = 24.f;
            auto card = CCNode::create();
            card->setContentSize({w, h});
            card->setAnchorPoint({0.5f, 0.5f});

            auto border = CCScale9Sprite::create("square02b_001.png");
            border->setContentSize({(w + 2.8f) * 2.f, (h + 2.8f) * 2.f});
            border->setScale(0.5f);
            border->setPosition({w * 0.5f, h * 0.5f});
            card->addChild(border, 0);

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setPosition({w * 0.5f, h * 0.5f});
            card->addChild(bg, 1);

            auto lbl = CCLabelBMFont::create(kPatternShort[i], "bigFont.fnt");
            lbl->setScale(0.195f);
            lbl->setColor({235, 240, 255});
            lbl->setPosition({w * 0.5f, h * 0.5f + 0.5f});
            card->addChild(lbl, 2);

            m_patternBorders[i] = border;
            m_patternBgs[i] = bg;

            auto btn = CCMenuItemSpriteExtra::create(card, this, menu_selector(AutoDecoPopup::onSelectPattern));
            btn->setTag(i);
            btn->setPosition({patXs[i % 5], patYs[i / 5]});
            menu->addChild(btn);
        }

        auto lblCol = CCLabelBMFont::create("PALET WARNA (12)", "bigFont.fnt");
        lblCol->setScale(0.25f);
        lblCol->setAnchorPoint({0.f, 0.5f});
        lblCol->setColor({195, 206, 232});
        lblCol->setPosition({16.f, 141.f});
        m_mainLayer->addChild(lblCol);

        // 3x4 Theme grid
        const float colXs[4] = {49.5f, 121.8f, 194.2f, 266.5f};
        const float colYs[3] = {119.f, 88.f, 57.f};
        for (int i = 0; i < 12; ++i) {
            float w = 67.f, h = 27.f;
            auto card = CCNode::create();
            card->setContentSize({w, h});
            card->setAnchorPoint({0.5f, 0.5f});

            auto border = CCScale9Sprite::create("square02b_001.png");
            border->setContentSize({(w + 2.8f) * 2.f, (h + 2.8f) * 2.f});
            border->setScale(0.5f);
            border->setPosition({w * 0.5f, h * 0.5f});
            card->addChild(border, 0);

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setColor({30, 33, 50});
            bg->setPosition({w * 0.5f, h * 0.5f});
            card->addChild(bg, 1);

            card->addChild(makeRectNode(6.5f, 13.5f, 17.5f, 9.f, kThemes[i].bg), 2);
            card->addChild(makeRectNode(24.75f, 13.5f, 17.5f, 9.f, kThemes[i].block), 2);
            card->addChild(makeRectNode(43.f, 13.5f, 17.5f, 9.f, kThemes[i].accent), 2);

            auto nameLbl = CCLabelBMFont::create(kThemes[i].shortName, "chatFont.fnt");
            nameLbl->setScale(0.42f);
            nameLbl->setColor({228, 234, 250});
            nameLbl->setPosition({w * 0.5f, 7.2f});
            card->addChild(nameLbl, 2);

            m_themeBorders[i] = border;

            auto btn = CCMenuItemSpriteExtra::create(card, this, menu_selector(AutoDecoPopup::onSelectTheme));
            btn->setTag(i);
            btn->setPosition({colXs[i % 4], colYs[i / 4]});
            menu->addChild(btn);
        }

        // Right Column: Live Animated Preview Card
        auto previewPanel = makeRoundedPanel(140.f, 176.f, {26, 29, 44}, 248, {68, 76, 112}, 220, 1.5f);
        previewPanel->setPosition({382.f, 132.f});
        m_mainLayer->addChild(previewPanel);

        auto pvHdr = CCLabelBMFont::create("LIVE PREVIEW", "bigFont.fnt");
        pvHdr->setScale(0.23f);
        pvHdr->setColor({178, 190, 224});
        pvHdr->setPosition({70.f, 163.f});
        previewPanel->addChild(pvHdr, 3);

        m_previewCanvas = CCNode::create();
        m_previewCanvas->setContentSize({122.f, 112.f});
        m_previewCanvas->setPosition({9.f, 44.f});
        previewPanel->addChild(m_previewCanvas, 3);

        m_previewThemeLbl = CCLabelBMFont::create("", "goldFont.fnt");
        m_previewThemeLbl->setScale(0.40f);
        m_previewThemeLbl->setPosition({70.f, 29.f});
        previewPanel->addChild(m_previewThemeLbl, 3);

        m_previewPatternLbl = CCLabelBMFont::create("", "chatFont.fnt");
        m_previewPatternLbl->setScale(0.46f);
        m_previewPatternLbl->setColor({195, 208, 236});
        m_previewPatternLbl->setPosition({70.f, 15.f});
        previewPanel->addChild(m_previewPatternLbl, 3);

        // Bottom Bar Toggles (5 pills) + Apply button
        auto makeToggleBtn = [&](float cx, const char* txt, SEL_MenuHandler cb, CCScale9Sprite*& outBg, CCLabelBMFont*& outLbl) {
            float w = 54.f, h = 25.f;
            auto node = CCNode::create();
            node->setContentSize({w, h});
            node->setAnchorPoint({0.5f, 0.5f});

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setPosition({w * 0.5f, h * 0.5f});
            node->addChild(bg, 0);

            auto lbl = CCLabelBMFont::create(txt, "bigFont.fnt");
            lbl->setScale(0.19f);
            lbl->setPosition({w * 0.5f, h * 0.5f + 0.5f});
            node->addChild(lbl, 1);

            outBg = bg;
            outLbl = lbl;

            auto btn = CCMenuItemSpriteExtra::create(node, this, cb);
            btn->setPosition({cx, 22.f});
            menu->addChild(btn);
        };

        makeToggleBtn(43.f, "Glow:ON", menu_selector(AutoDecoPopup::onToggleGlow), m_glowBg, m_glowLbl);
        makeToggleBtn(101.f, "Shdw:OF", menu_selector(AutoDecoPopup::onToggleShadow), m_shdwBg, m_shdwLbl);
        makeToggleBtn(159.f, "BH:ON", menu_selector(AutoDecoPopup::onToggleBH), m_bhBg, m_bhLbl);
        makeToggleBtn(217.f, "BG:ON", menu_selector(AutoDecoPopup::onToggleBG), m_bgBg, m_bgLbl);
        makeToggleBtn(275.f, "Hide:ON", menu_selector(AutoDecoPopup::onToggleHide), m_hideBg, m_hideLbl);

        {
            float w = 140.f, h = 28.f;
            auto node = CCNode::create();
            node->setContentSize({w, h});
            node->setAnchorPoint({0.5f, 0.5f});

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setPosition({w * 0.5f, h * 0.5f});
            node->addChild(bg, 0);

            auto lbl = CCLabelBMFont::create("TERAPKAN DECO", "bigFont.fnt");
            lbl->setScale(0.28f);
            lbl->setColor({16, 20, 32});
            lbl->setPosition({w * 0.5f, h * 0.5f + 0.5f});
            node->addChild(lbl, 1);

            m_applyBg = bg;

            auto btn = CCMenuItemSpriteExtra::create(node, this, menu_selector(AutoDecoPopup::onApplyDeco));
            btn->setPosition({382.f, 22.f});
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
        if (drawSh) {
            parent->addChild(makeRectNode(x + bx0 + 2.5f, y + by0 - 2.6f, bx1 - bx0, by1 - by0, t.shadow), 2);
        }
        if (m_addGlow) {
            if (!hasTop) parent->addChild(makeRectNode(x + bx0 - 1.f, y + sz - 1.5f, bx1 - bx0 + 2.f, 4.5f, t.accent, 65), 3);
            if (!hasLeft) parent->addChild(makeRectNode(x - 2.5f, y + by0 - 1.f, 4.5f, by1 - by0 + 2.f, t.accent, 55), 3);
            if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.f, y + by0 - 1.f, 4.5f, by1 - by0 + 2.f, t.accent, 55), 3);
        }

        ccColor3B baseC = (m_pattern == DecoPattern::BlackHole) ? ccColor3B{0, 0, 0} : t.block;
        parent->addChild(makeRectNode(x + bx0, y + by0, bx1 - bx0, by1 - by0, baseC), 4);

        switch (m_pattern) {
            case DecoPattern::Lineless: break;
            case DecoPattern::BevelCap:
                if (!hasTop) {
                    parent->addChild(makeRectNode(x + bx0, y + sz - 5.6f * sc, bx1 - bx0, 5.6f * sc, t.trim), 5);
                    parent->addChild(makeRectNode(x + bx0, y + sz - 2.0f * sc, bx1 - bx0, 2.0f * sc, t.accent), 6);
                }
                if (!hasBottom) parent->addChild(makeRectNode(x + bx0, y, bx1 - bx0, 4.2f * sc, t.shadow), 5);
                if (!hasLeft) parent->addChild(makeRectNode(x, y, 2.4f * sc, sz, t.inner), 5);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.4f * sc, y, 2.4f * sc, sz, t.inner), 5);
                break;
            case DecoPattern::Layer3D: {
                float px0 = hasLeft ? bx0 : 4.6f * sc;
                float px1 = hasRight ? bx1 : sz - 4.6f * sc;
                float py0 = hasBottom ? by0 : 4.6f * sc;
                float py1 = hasTop ? by1 : sz - 4.6f * sc;
                parent->addChild(makeRectNode(x + px0, y + py0, px1 - px0, py1 - py0, t.inner), 5);
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.0f * sc, bx1 - bx0, 2.0f * sc, t.accent), 6);
                if (!hasLeft) parent->addChild(makeRectNode(x + 4.6f * sc, y + py0, 2.0f * sc, py1 - py0, t.trim), 6);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 6.6f * sc, y + py0, 2.0f * sc, py1 - py0, t.trim), 6);
                break;
            }
            case DecoPattern::Stripe:
                if (checker) parent->addChild(makeRectNode(x + bx0, y + by0, bx1 - bx0, by1 - by0, t.inner), 5);
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.6f * sc, bx1 - bx0, 2.6f * sc, t.accent), 6);
                if (!hasLeft) parent->addChild(makeRectNode(x, y + by0, 2.2f * sc, by1 - by0, t.trim), 6);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.2f * sc, y + by0, 2.2f * sc, by1 - by0, t.trim), 6);
                break;
            case DecoPattern::Tech:
                parent->addChild(makeRectNode(x + (hasLeft ? bx0 : 3.2f * sc), y + (hasBottom ? by0 : 3.2f * sc), (hasRight ? bx1 : sz - 3.2f * sc) - (hasLeft ? bx0 : 3.2f * sc), (hasTop ? by1 : sz - 3.2f * sc) - (hasBottom ? by0 : 3.2f * sc), t.inner), 5);
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.0f * sc, bx1 - bx0, 2.0f * sc, t.trim), 6);
                if (checker) {
                    parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, 6.8f * sc, 6.8f * sc, 45.f, t.trim), 7);
                    parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, 3.2f * sc, 3.2f * sc, 45.f, t.accent), 8);
                }
                break;
            case DecoPattern::Shadow:
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.2f * sc, bx1 - bx0, 2.2f * sc, t.accent), 6);
                if (!hasLeft) parent->addChild(makeRectNode(x, y + by0, 1.9f * sc, by1 - by0, t.trim), 6);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 1.9f * sc, y + by0, 1.9f * sc, by1 - by0, t.trim), 6);
                break;
            case DecoPattern::BlackHole:
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.4f * sc, bx1 - bx0, 2.4f * sc, t.accent), 6);
                if (!hasLeft) parent->addChild(makeRectNode(x, y + by0, 2.0f * sc, by1 - by0, t.trim), 6);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.0f * sc, y + by0, 2.0f * sc, by1 - by0, t.trim), 6);
                if (checker) {
                    parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, 6.5f * sc, 6.5f * sc, 45.f, t.accent, 110), 6);
                    parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, 3.f * sc, 3.f * sc, 45.f, t.block), 7);
                }
                break;
            case DecoPattern::Anathema:
                parent->addChild(makeRectNode(x + (hasLeft ? bx0 : 4.2f * sc), y + (hasBottom ? by0 : 4.2f * sc), (hasRight ? bx1 : sz - 4.2f * sc) - (hasLeft ? bx0 : 4.2f * sc), (hasTop ? by1 : sz - 4.2f * sc) - (hasBottom ? by0 : 4.2f * sc), t.shadow), 5);
                if (checker) parent->addChild(makeRectNode(x + sz * 0.3f, y + sz * 0.3f, sz * 0.4f, sz * 0.4f, {0, 0, 0}), 6);
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.2f * sc, bx1 - bx0, 2.2f * sc, t.accent), 7);
                if (!hasLeft) parent->addChild(makeRectNode(x, y + by0, 2.0f * sc, by1 - by0, t.inner), 6);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.0f * sc, y + by0, 2.0f * sc, by1 - by0, t.inner), 6);
                break;
            case DecoPattern::Cosmic:
                parent->addChild(makeRectNode(x + (hasLeft ? bx0 : 3.4f * sc), y + (hasBottom ? by0 : 3.4f * sc), (hasRight ? bx1 : sz - 3.4f * sc) - (hasLeft ? bx0 : 3.4f * sc), (hasTop ? by1 : sz - 3.4f * sc) - (hasBottom ? by0 : 3.4f * sc), t.inner), 5);
                parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, sz * 0.85f, 1.5f, 45.f, t.trim), 6);
                parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, sz * 0.85f, 1.5f, -45.f, t.trim), 6);
                parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, 4.2f * sc, 4.2f * sc, 45.f, t.accent), 7);
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.0f * sc, bx1 - bx0, 2.0f * sc, t.accent), 7);
                break;
            case DecoPattern::Neon:
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 1.8f * sc, bx1 - bx0, 1.8f * sc, t.accent), 7);
                if (!hasBottom) parent->addChild(makeRectNode(x + bx0, y, bx1 - bx0, 1.8f * sc, t.accent), 7);
                if (!hasLeft) parent->addChild(makeRectNode(x, y + by0, 1.8f * sc, by1 - by0, t.accent), 7);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 1.8f * sc, y + by0, 1.8f * sc, by1 - by0, t.accent), 7);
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
            float hw = (sz * 0.5f) * ((sz - y1) / sz);
            if (m_addShadow || m_pattern == DecoPattern::Shadow)
                parent->addChild(makeRectNode(cx - hw + 2.2f, baseY + y0 - 2.2f, hw * 2.f, dy + 0.3f, t.shadow), 2);
            ccColor3B col = (m_pattern == DecoPattern::Stripe && (i % 3 == 1)) ? t.inner : fillC;
            parent->addChild(makeRectNode(cx - hw, baseY + y0, hw * 2.f, dy + 0.3f, col), 5);
        }
        bool isLineless = (m_pattern == DecoPattern::Lineless);
        float len = std::sqrt((sz * 0.5f) * (sz * 0.5f) + sz * sz);
        float deg = std::atan2(sz * 0.5f, sz) * kRadToDeg;
        if (m_addGlow) {
            parent->addChild(makeRotRectNode(cx - sz * 0.23f, baseY + sz * 0.48f, 4.4f, len, deg, t.accent, 65), 4);
            parent->addChild(makeRotRectNode(cx + sz * 0.23f, baseY + sz * 0.48f, 4.4f, len, -deg, t.accent, 65), 4);
        }
        ccColor3B leftC = isLineless ? t.block : ((m_pattern == DecoPattern::BevelCap || m_pattern == DecoPattern::Shadow || m_pattern == DecoPattern::Neon || m_pattern == DecoPattern::BlackHole) ? t.accent : t.trim);
        parent->addChild(makeRotRectNode(cx - sz * 0.23f, baseY + sz * 0.48f, isLineless ? 1.3f : 1.9f, len * 0.94f, deg, leftC), 6);
        parent->addChild(makeRotRectNode(cx + sz * 0.23f, baseY + sz * 0.48f, isLineless ? 1.3f : 1.9f, len * 0.94f, -deg, isLineless ? t.block : t.trim), 6);
    }

    void drawMiniSlopeRightDesc(CCNode* parent, float x, float y, float sz, const DecoTheme& t) {
        int strips = 10;
        float dy = sz / static_cast<float>(strips);
        ccColor3B fillC = (m_pattern == DecoPattern::BlackHole) ? ccColor3B{0, 0, 0} : t.block;
        for (int i = 0; i < strips - 1; ++i) {
            float y0 = i * dy;
            float y1 = y0 + dy;
            float sw = sz * ((sz - y1) / sz);
            ccColor3B col = (m_pattern == DecoPattern::Stripe && (i % 3 == 1)) ? t.inner : fillC;
            parent->addChild(makeRectNode(x, y + y0, sw, dy + 0.3f, col), 4);
        }
        bool isLineless = (m_pattern == DecoPattern::Lineless);
        float len = sz * 1.4142f;
        if (m_addGlow) parent->addChild(makeRotRectNode(x + sz * 0.47f, y + sz * 0.47f, len, 5.2f, 45.f, t.accent, 65), 3);
        parent->addChild(makeRotRectNode(x + sz * 0.47f, y + sz * 0.47f, len * 0.96f, isLineless ? 1.9f : 2.6f, 45.f, isLineless ? t.block : t.trim), 6);
        if (!isLineless) parent->addChild(makeRotRectNode(x + sz * 0.48f, y + sz * 0.49f, len * 0.96f, 1.2f, 45.f, t.accent), 7);
    }

    void drawMiniSpinningSaw(CCNode* parent, float cx, float cy, float radius, const DecoTheme& t) {
        float outerSq = radius * 1.4142f;
        if (m_addShadow || m_pattern == DecoPattern::Shadow) {
            for (int i = 0; i < 3; ++i)
                parent->addChild(makeRotRectNode(cx + 2.2f, cy - 2.4f, outerSq, outerSq, i * 30.f, t.shadow), 2);
        }

        auto sawPivot = CCNode::create();
        sawPivot->setContentSize({0.f, 0.f});
        sawPivot->ignoreAnchorPointForPosition(false);
        sawPivot->setAnchorPoint({0.5f, 0.5f});
        sawPivot->setPosition({cx, cy});
        parent->addChild(sawPivot, 5);

        if (m_addGlow) {
            for (int i = 0; i < 3; ++i)
                sawPivot->addChild(makeRotRectNode(0.f, 0.f, outerSq * 1.2f, outerSq * 1.2f, i * 30.f, t.accent, 55), 0);
        }
        int n = (m_pattern == DecoPattern::Tech || m_pattern == DecoPattern::Cosmic) ? 2 : 3;
        float step = 90.f / static_cast<float>(n);
        ccColor3B outerC = (m_pattern == DecoPattern::Lineless) ? t.block : ((m_pattern == DecoPattern::Neon || m_pattern == DecoPattern::Cosmic) ? t.accent : t.trim);
        ccColor3B bodyC = (m_pattern == DecoPattern::BlackHole) ? ccColor3B{0, 0, 0} : t.block;
        for (int i = 0; i < n; ++i) sawPivot->addChild(makeRotRectNode(0.f, 0.f, outerSq, outerSq, i * step, outerC), 1);
        for (int i = 0; i < n; ++i) sawPivot->addChild(makeRotRectNode(0.f, 0.f, outerSq * 0.80f, outerSq * 0.80f, i * step, bodyC), 2);
        sawPivot->addChild(makeRotRectNode(0.f, 0.f, outerSq * 0.24f, outerSq * 0.24f, 45.f, (m_pattern == DecoPattern::Lineless) ? t.block : t.accent), 3);

        sawPivot->runAction(CCRepeatForever::create(CCRotateBy::create(2.8f, 360.f)));
    }

    void drawMiniBlackHole(CCNode* parent, float cx, float cy, float r, const DecoTheme& t) {
        auto bhRoot = CCNode::create();
        bhRoot->setPosition({cx, cy});
        parent->addChild(bhRoot, 2);

        for (int i = 0; i < 2; ++i)
            bhRoot->addChild(makeRotRectNode(0.f, 0.f, r * 2.4f, r * 2.4f, i * 45.f, t.accent, 38), 0);
        bhRoot->addChild(makeRotRectNode(0.f, 0.f, r * 3.0f, r * 0.25f, -12.f, t.accent, 70), 1);

        auto outer = CCNode::create();
        outer->setContentSize({0.f, 0.f});
        for (int i = 0; i < 6; ++i) {
            float ang = i * 60.f;
            float rad = ang * kDegToRad;
            outer->addChild(makeRotRectNode(std::cos(rad) * r * 1.32f, std::sin(rad) * r * 1.32f, r * 0.55f, r * 0.18f, ang + 90.f, (i & 1) ? t.accent : t.trim), 1);
        }
        bhRoot->addChild(outer, 2);
        outer->runAction(CCRepeatForever::create(CCRotateBy::create(7.0f, 360.f)));

        auto inner = CCNode::create();
        inner->setContentSize({0.f, 0.f});
        for (int i = 0; i < 3; ++i)
            inner->addChild(makeRotRectNode(0.f, 0.f, r * 1.48f, r * 0.18f, i * 60.f, t.accent, 190), 1);
        bhRoot->addChild(inner, 3);
        inner->runAction(CCRepeatForever::create(CCRotateBy::create(3.2f, -360.f)));

        for (int i = 0; i < 3; ++i)
            bhRoot->addChild(makeRotRectNode(0.f, 0.f, r * 0.90f, r * 0.90f, i * 30.f, t.accent), 4);
        for (int i = 0; i < 3; ++i)
            bhRoot->addChild(makeRotRectNode(0.f, 0.f, r * 0.78f, r * 0.78f, i * 30.f, {0, 0, 0}), 5);

        bhRoot->runAction(CCRepeatForever::create(
            CCSequence::create(CCMoveBy::create(1.8f, {0.f, 4.5f}), CCMoveBy::create(1.8f, {0.f, -4.5f}), nullptr)
        ));
    }

    void refreshUI() {
        const auto& theme = kThemes[m_themeIdx];
        int patIdx = static_cast<int>(m_pattern);

        if (m_accentLine) m_accentLine->setColor(theme.accent);
        if (m_applyBg) m_applyBg->setColor(theme.accent);

        for (int i = 0; i < 10; ++i) {
            bool active = (i == patIdx);
            m_patternBorders[i]->setColor(active ? theme.accent : ccColor3B{52, 58, 84});
            m_patternBgs[i]->setColor(active ? blendColor({28, 31, 48}, theme.trim, 0.36f) : ccColor3B{28, 31, 48});
        }
        for (int i = 0; i < 12; ++i) {
            bool active = (i == m_themeIdx);
            m_themeBorders[i]->setColor(active ? kThemes[i].accent : ccColor3B{52, 58, 84});
        }

        auto styleToggle = [](CCLabelBMFont* lbl, CCScale9Sprite* bg, bool on, const char* onTxt, const char* offTxt, ccColor3B onCol) {
            lbl->setString(on ? onTxt : offTxt);
            bg->setColor(on ? onCol : ccColor3B{48, 52, 68});
        };
        styleToggle(m_glowLbl, m_glowBg, m_addGlow, "Glow:ON", "Glow:OF", {106, 68, 176});
        styleToggle(m_shdwLbl, m_shdwBg, m_addShadow, "Shdw:ON", "Shdw:OF", {68, 72, 112});
        styleToggle(m_bhLbl, m_bhBg, m_addBlackHole, "BH:ON", "BH:OF", {84, 48, 146});
        styleToggle(m_bgLbl, m_bgBg, m_applyBG, "BG:ON", "BG:OF", {42, 118, 92});
        styleToggle(m_hideLbl, m_hideBg, m_hideOri, "Hide:ON", "Hide:OF", {52, 98, 162});

        m_previewThemeLbl->setString(theme.fullName);
        m_previewPatternLbl->setString(kPatternFull[patIdx]);

        // Redraw live preview with accurate gradient BG + animated Black Hole + spinning Saw
        m_previewCanvas->removeAllChildren();
        for (int i = 0; i < 6; ++i) {
            float bh = 112.f / 6.f;
            ccColor3B c = blendColor(theme.bg, theme.bgTop, i / 5.f);
            m_previewCanvas->addChild(makeRectNode(0.f, i * bh, 122.f, bh + 1.f, c), 0);
        }
        if (theme.isDark) {
            m_previewCanvas->addChild(makeRotRectNode(24.f, 92.f, 2.5f, 2.5f, 45.f, theme.accent, 180), 1);
            m_previewCanvas->addChild(makeRotRectNode(62.f, 100.f, 2.f, 2.f, 45.f, {255, 255, 255}, 150), 1);
            m_previewCanvas->addChild(makeRotRectNode(104.f, 88.f, 2.5f, 2.5f, 45.f, theme.accent, 165), 1);
            m_previewCanvas->addChild(makeRotRectNode(74.f, 70.f, 84.f, 10.f, -24.f, theme.accent, 34), 1);
        } else {
            m_previewCanvas->addChild(makeRotRectNode(32.f, 62.f, 16.f, 112.f, 18.f, {255, 255, 255}, 24), 1);
            m_previewCanvas->addChild(makeRectNode(0.f, 19.f, 122.f, 14.f, blendColor(theme.bg, theme.bgTop, 0.25f)), 1);
        }

        if (m_addBlackHole || m_pattern == DecoPattern::BlackHole) {
            drawMiniBlackHole(m_previewCanvas, 60.f, 78.f, 14.f, theme);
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
        drawMiniSpinningSaw(m_previewCanvas, 96.f, 74.f, 14.f, theme);
    }

    void onSelectPattern(CCObject* sender) {
        m_pattern = static_cast<DecoPattern>(std::clamp(sender->getTag(), 0, 9));
        this->refreshUI();
    }
    void onSelectTheme(CCObject* sender) {
        m_themeIdx = std::clamp(sender->getTag(), 0, 11);
        this->refreshUI();
    }
    void onToggleGlow(CCObject*) { m_addGlow = !m_addGlow; this->refreshUI(); }
    void onToggleShadow(CCObject*) { m_addShadow = !m_addShadow; this->refreshUI(); }
    void onToggleBH(CCObject*) { m_addBlackHole = !m_addBlackHole; this->refreshUI(); }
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
            m_applyBG, m_addGlow, m_addShadow, m_addBlackHole, m_hideOri, counts
        );

        if (!decoStr.empty()) {
            m_editorUI->deselectAll();
            m_editorUI->pasteObjects(decoStr, false, false);

            std::string summary;
            auto pushPart = [&](int n, const char* label) {
                if (n <= 0) return;
                if (!summary.empty()) summary += " • ";
                summary += fmt::format("{} {}", n, label);
            };
            pushPart(counts.blocks, "blok");
            pushPart(counts.spikes, "spike");
            pushPart(counts.saws, "saw");
            pushPart(counts.slopes, "slope");
            if (counts.blackHoles > 0) pushPart(counts.blackHoles, "BH");
            if (counts.builtBG) summary += summary.empty() ? "BG diupdate" : " • BG";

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
