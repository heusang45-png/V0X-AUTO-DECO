#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/utils/cocos.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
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
    Shadow = 5
};

struct DecoTheme {
    const char* shortName;
    const char* fullName;
    ccColor3B bg;
    ccColor3B ground1;
    ccColor3B ground2;
    ccColor3B line;
    ccColor3B block;   // Col 1: Base block / fill
    ccColor3B inner;   // Col 2: Inner panel / secondary tone
    ccColor3B trim;    // Col 3: Outer border / top cap / bevel
    ccColor3B accent;  // Col 4: Highlight / bright accent
    ccColor3B shadow;  // Col 5: Drop shadow / deep edge
};

static const std::array<DecoTheme, 8> kThemes = {{
    {"Sky", "Sky Flat",
        {74, 154, 184}, {26, 108, 194}, {22, 68, 165}, {22, 68, 165},
        {26, 108, 194}, {21, 86, 162}, {56, 146, 224}, {132, 214, 255}, {14, 58, 128}},
    {"Mint", "Ice Mint",
        {79, 174, 168}, {30, 111, 120}, {21, 82, 92}, {21, 82, 92},
        {35, 133, 138}, {27, 108, 114}, {84, 196, 192}, {182, 247, 238}, {17, 69, 78}},
    {"Void", "Void Violet",
        {24, 15, 41}, {18, 10, 33}, {11, 6, 20}, {72, 42, 122},
        {43, 24, 72}, {30, 16, 52}, {110, 66, 184}, {199, 156, 255}, {14, 7, 26}},
    {"Coral", "Sunset Coral",
        {217, 124, 108}, {122, 50, 72}, {86, 31, 51}, {86, 31, 51},
        {156, 65, 84}, {126, 48, 66}, {240, 138, 120}, {255, 209, 184}, {76, 26, 43}},
    {"Rose", "Rose Noir",
        {58, 27, 44}, {36, 16, 28}, {24, 10, 19}, {138, 48, 82},
        {91, 35, 61}, {65, 23, 43}, {201, 74, 118}, {255, 148, 182}, {30, 11, 21}},
    {"Cosmic", "Cosmic Indigo",
        {19, 27, 56}, {13, 19, 41}, {8, 12, 28}, {52, 88, 180},
        {30, 46, 94}, {22, 34, 71}, {63, 114, 232}, {108, 232, 255}, {11, 17, 38}},
    {"Crimsn", "Anathema Dark",
        {26, 16, 20}, {18, 10, 14}, {10, 5, 7}, {118, 22, 42},
        {45, 23, 30}, {30, 15, 20}, {155, 29, 54}, {230, 76, 102}, {13, 6, 9}},
    {"Slate", "Clean Slate",
        {57, 66, 82}, {36, 43, 55}, {25, 31, 40}, {84, 98, 122},
        {43, 51, 66}, {33, 39, 51}, {107, 122, 148}, {215, 227, 245}, {21, 26, 36}}
}};

static const char* kPatternShort[6] = {
    "Lineless", "Bevel Cap", "Layer 3D", "Stripe", "Tech", "Shadow"
};

static const char* kPatternFull[6] = {
    "Lineless Flat", "Bevel Top Trim", "Layered 3D Panel",
    "Clean Stripe", "Tech Perimeter", "Floating Shadow"
};

static ccColor3B blendColor(ccColor3B a, ccColor3B b, float t) {
    t = std::clamp(t, 0.f, 1.f);
    return {
        static_cast<GLubyte>(std::clamp(a.r + (b.r - a.r) * t, 0.f, 255.f)),
        static_cast<GLubyte>(std::clamp(a.g + (b.g - a.g) * t, 0.f, 255.f)),
        static_cast<GLubyte>(std::clamp(a.b + (b.b - a.b) * t, 0.f, 255.f))
    };
}

static void setChannelColor(LevelEditorLayer* editorLayer, int channelID, ccColor3B color, bool blending) {
    if (!editorLayer || !editorLayer->m_levelSettings || !editorLayer->m_levelSettings->m_effectManager) return;
    if (auto action = editorLayer->m_levelSettings->m_effectManager->getColorAction(channelID)) {
        action->m_fromColor = color;
        action->m_toColor = color;
        action->m_fromOpacity = 1.f;
        action->m_toOpacity = 1.f;
        action->m_blending = blending;
    }
}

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
    int zLayer, int zOrder, int colChannel, float worldOffX = 0.f, float worldOffY = 0.f
) {
    if (w <= 0.25f || h <= 0.25f) return "";
    CCPoint wp = localToWorld(tr, lx, ly, worldOffX, worldOffY);
    float r = (tr.flipX != tr.flipY) ? -localRotDeg : localRotDeg;
    return fmt::format(
        "1,211,2,{:.2f},3,{:.2f},6,{:.2f},20,1,21,{},24,{},25,{},128,{:.3f},129,{:.3f},57,99;",
        wp.x, wp.y, tr.rotDeg + r, colChannel, zLayer, zOrder, w / 30.f, h / 30.f
    );
}

static std::string makeRectLocal(
    float cx, float cy, float rotDeg, float sx, float sy,
    float x0, float x1, float y0, float y1,
    int zLayer, int zOrder, int colChannel,
    float worldOffX = 0.f, float worldOffY = 0.f
) {
    float w = (x1 - x0) * sx;
    float h = (y1 - y0) * sy;
    if (w <= 0.2f || h <= 0.2f) return "";

    ObjTransform tr{cx, cy, rotDeg, false, false};
    float lx = (x0 + x1) * 0.5f * sx;
    float ly = (y0 + y1) * 0.5f * sy;
    return makeOrientedRect(tr, lx, ly, w, h, 0.f, zLayer, zOrder, colChannel, worldOffX, worldOffY);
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

static void appendSpikeDeco(
    std::string& out, const ObjTransform& tr, float rawW, float rawH,
    DecoPattern pattern, bool drawShadow
) {
    float w = rawW + 0.8f;
    float h = rawH + 0.8f;
    float hw = w * 0.5f;
    float hh = h * 0.5f;

    int strips = std::clamp(static_cast<int>(std::ceil(h / 1.9f)), 10, 20);
    float dy = h / static_cast<float>(strips);

    if (drawShadow) {
        int sStrips = std::clamp(strips / 2, 5, 9);
        float sdy = h / static_cast<float>(sStrips);
        for (int i = 0; i < sStrips - 1; ++i) {
            float y0 = -hh + i * sdy;
            float y1 = y0 + sdy;
            float tTop = (hh - y1) / h;
            float shw = hw * tTop;
            out += makeOrientedRect(tr, 0.f, (y0 + y1) * 0.5f, shw * 2.f + 0.1f, sdy + 0.35f, 0.f, 1, 5, 5, 4.0f, -4.5f);
        }
    }

    // Fill horizontal strips strictly inside triangle
    for (int i = 0; i < strips - 1; ++i) {
        float y0 = -hh + i * dy;
        float y1 = y0 + dy;
        float tTop = (hh - y1) / h;
        float shw = hw * tTop;
        int col = 1;
        if (pattern == DecoPattern::Stripe && (i % 3 == 1)) col = 2;
        out += makeOrientedRect(tr, 0.f, (y0 + y1) * 0.5f, shw * 2.f + 0.15f, dy + 0.3f, 0.f, 3, 24, col);
    }

    // Inner recessed triangle layer for Layer3D / Tech
    if (pattern == DecoPattern::Layer3D || pattern == DecoPattern::Tech) {
        int inStrips = 8;
        float ih = h * 0.62f;
        float iw = w * 0.58f;
        float iyBase = -hh + h * 0.1f;
        float idy = ih / static_cast<float>(inStrips);
        for (int i = 0; i < inStrips - 1; ++i) {
            float y0 = iyBase + i * idy;
            float y1 = y0 + idy;
            float tTop = (iyBase + ih - y1) / ih;
            float shw = (iw * 0.5f) * tTop;
            out += makeOrientedRect(tr, 0.f, (y0 + y1) * 0.5f, shw * 2.f + 0.1f, idy + 0.3f, 0.f, 3, 25, 2);
        }
    }

    // Smooth diagonal edge beams covering staircase edges cleanly
    float edgeLen = std::sqrt(hw * hw + h * h);
    float ux = hw / edgeLen;
    float uy = h / edgeLen;
    float nx = h / edgeLen;
    float ny = -hw / edgeLen;
    float stepErr = (hw / static_cast<float>(strips)) * nx;

    bool isLineless = (pattern == DecoPattern::Lineless);
    float beamT = isLineless ? std::max(1.35f, stepErr * 1.45f) : std::max(2.0f, stepErr * 1.9f);
    float sBot = beamT * 0.2f;
    float sTop = beamT * 0.55f;
    float useLen = std::max(0.5f, edgeLen - sBot - sTop);
    float tMid = (sBot + (edgeLen - sTop)) * 0.5f;

    float lcx = -hw + ux * tMid + nx * (beamT * 0.5f);
    float lcy = -hh + uy * tMid + ny * (beamT * 0.5f);
    float edgeDeg = std::atan2(hw, h) * kRadToDeg;

    int leftCol = isLineless ? 1 : ((pattern == DecoPattern::BevelCap || pattern == DecoPattern::Shadow) ? 4 : 3);
    int rightCol = isLineless ? 1 : 3;

    out += makeOrientedRect(tr, lcx, lcy, beamT, useLen, edgeDeg, 3, 26, leftCol);
    out += makeOrientedRect(tr, -lcx, lcy, beamT, useLen, -edgeDeg, 3, 26, rightCol);

    // Tiny sharp apex tip
    out += makeOrientedRect(tr, 0.f, hh - 1.15f, std::min(1.25f, beamT * 0.7f), 2.3f, 0.f, 3, 27, leftCol);

    // Bottom edge trim & pattern details
    if (!isLineless) {
        int baseCol = (pattern == DecoPattern::BevelCap) ? 5 : 3;
        out += makeOrientedRect(tr, 0.f, -hh + 0.9f, w, 1.8f, 0.f, 3, 26, baseCol);
    }
    if (pattern == DecoPattern::Tech) {
        float dSz = std::min(hw, hh) * 0.34f;
        out += makeOrientedRect(tr, 0.f, -hh * 0.42f, dSz, dSz, 45.f, 3, 27, 3);
        out += makeOrientedRect(tr, 0.f, -hh * 0.42f, dSz * 0.5f, dSz * 0.5f, 45.f, 3, 28, 4);
    } else if (pattern == DecoPattern::Layer3D) {
        out += makeOrientedRect(tr, 0.f, -hh * 0.16f, 1.4f, h * 0.42f, 0.f, 3, 27, 3);
    } else if (pattern == DecoPattern::Stripe) {
        out += makeOrientedRect(tr, 0.f, -hh + 3.4f, w * 0.72f, 1.3f, 0.f, 3, 27, 4);
    }
}

static void appendSlopeDeco(
    std::string& out, const ObjTransform& tr, float rawW, float rawH,
    DecoPattern pattern, bool drawShadow
) {
    // GD default slope (unflipped, rot 0): right-angle bottom-right, rising (-hw,-hh) -> (+hw,+hh)
    float w = rawW + 0.7f;
    float h = rawH + 0.7f;
    float hw = w * 0.5f;
    float hh = h * 0.5f;

    int strips = std::clamp(static_cast<int>(std::ceil(h / 2.2f)), 10, 18);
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

    for (int i = 0; i < strips - 1; ++i) {
        float y0 = -hh + i * dy;
        float y1 = y0 + dy;
        float xHyp = -hw + w * ((y1 + hh) / h);
        float sw = hw - xHyp;
        int col = 1;
        if (pattern == DecoPattern::Stripe && (i % 3 == 1)) col = 2;
        out += makeOrientedRect(tr, (xHyp + hw) * 0.5f, (y0 + y1) * 0.5f, sw + 0.25f, dy + 0.3f, 0.f, 3, 20, col);
    }

    // Inner shade panel for Layer3D / Tech
    if (pattern == DecoPattern::Layer3D || pattern == DecoPattern::Tech) {
        int inStrips = 8;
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
            out += makeOrientedRect(tr, (xHyp + xRight) * 0.5f, (y0 + y1) * 0.5f, sw + 0.15f, idy + 0.3f, 0.f, 3, 21, 2);
        }
    }

    // Smooth diagonal hypotenuse beam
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

    out += makeOrientedRect(tr, bcx, bcy, useLen, beamT, hypDeg, 3, 22, isLineless ? 1 : 3);

    if (!isLineless) {
        // Crisp highlight lip along outer slope edge
        float hiT = 1.6f;
        float hcx = -hw + ux * tMid + nx * (hiT * 0.5f);
        float hcy = -hh + uy * tMid + ny * (hiT * 0.5f);
        out += makeOrientedRect(tr, hcx, hcy, useLen, hiT, hypDeg, 3, 23, 4);

        // Bottom & right perimeter bars
        int botCol = (pattern == DecoPattern::BevelCap) ? 5 : 3;
        int sideCol = (pattern == DecoPattern::BevelCap) ? 2 : 3;
        out += makeOrientedRect(tr, 0.f, -hh + 1.1f, w, 2.2f, 0.f, 3, 22, botCol);
        out += makeOrientedRect(tr, hw - 1.1f, 0.f, 2.2f, h, 0.f, 3, 22, sideCol);

        if (pattern == DecoPattern::Tech) {
            float dSz = std::min(hw, hh) * 0.4f;
            out += makeOrientedRect(tr, hw * 0.36f, -hh * 0.36f, dSz, dSz, 45.f, 3, 24, 3);
            out += makeOrientedRect(tr, hw * 0.36f, -hh * 0.36f, dSz * 0.5f, dSz * 0.5f, 45.f, 3, 25, 4);
        } else if (pattern == DecoPattern::Stripe) {
            out += makeOrientedRect(tr, hw * 0.46f, -hh + 4.4f, 3.2f, 3.2f, 0.f, 3, 24, 4);
        }
    }
}

static void appendSawDeco(
    std::string& out, const ObjTransform& tr, float radius,
    DecoPattern pattern, bool drawShadow
) {
    float r = std::max(8.f, radius * 1.03f);
    float outerSq = r * 1.4142f; // Corner radius = r

    if (drawShadow) {
        for (int i = 0; i < 3; ++i) {
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 30.f, 1, 5, 5, 4.0f, -4.5f);
        }
    }

    switch (pattern) {
        case DecoPattern::Lineless: {
            // 12-tooth clean flat sawblade
            for (int i = 0; i < 3; ++i) {
                out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 30.f, 3, 24, 1);
            }
            break;
        }
        case DecoPattern::BevelCap: {
            for (int i = 0; i < 3; ++i)
                out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 30.f, 3, 24, 3);
            for (int i = 0; i < 3; ++i)
                out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.84f, outerSq * 0.84f, i * 30.f, 3, 25, 1);
            for (int i = 0; i < 2; ++i)
                out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.50f, outerSq * 0.50f, i * 45.f, 3, 26, 2);
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.24f, outerSq * 0.24f, 45.f, 3, 27, 4);
            break;
        }
        case DecoPattern::Layer3D: {
            for (int i = 0; i < 4; ++i)
                out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 22.5f, 3, 24, 3);
            for (int i = 0; i < 4; ++i)
                out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.82f, outerSq * 0.82f, i * 22.5f, 3, 25, 1);
            for (int i = 0; i < 2; ++i)
                out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.56f, outerSq * 0.56f, i * 45.f, 3, 26, 2);
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.30f, outerSq * 0.30f, 45.f, 3, 27, 3);
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.16f, outerSq * 0.16f, 0.f, 3, 28, 4);
            break;
        }
        case DecoPattern::Stripe: {
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, 0.f, 3, 24, 1);
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, 45.f, 3, 24, 2);
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.72f, outerSq * 0.72f, 22.5f, 3, 25, 3);
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.56f, outerSq * 0.56f, 22.5f, 3, 26, 1);
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.24f, outerSq * 0.24f, 0.f, 3, 27, 4);
            break;
        }
        case DecoPattern::Tech: {
            // Sharp 8-tooth geometric saw
            for (int i = 0; i < 2; ++i)
                out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 45.f, 3, 24, 3);
            for (int i = 0; i < 2; ++i)
                out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.78f, outerSq * 0.78f, 22.5f + i * 45.f, 3, 25, 1);
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.46f, outerSq * 0.46f, 0.f, 3, 26, 2);
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.30f, outerSq * 0.30f, 45.f, 3, 27, 3);
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.16f, outerSq * 0.16f, 45.f, 3, 28, 4);
            break;
        }
        case DecoPattern::Shadow: {
            for (int i = 0; i < 3; ++i)
                out += makeOrientedRect(tr, 0.f, 0.f, outerSq, outerSq, i * 30.f, 3, 24, 1);
            for (int i = 0; i < 2; ++i)
                out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.42f, outerSq * 0.42f, i * 45.f, 3, 26, 3);
            out += makeOrientedRect(tr, 0.f, 0.f, outerSq * 0.22f, outerSq * 0.22f, 45.f, 3, 27, 4);
            break;
        }
    }
}

struct SolidInfo {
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
};

static std::string buildAutoDecoString(
    CCArray* selectedObjs, DecoPattern pattern, int themeIdx,
    LevelEditorLayer* editorLayer, bool applyColors, bool addShadow, bool hideOri,
    DecoCounts& counts
) {
    counts = {};
    const auto& theme = kThemes[std::clamp(themeIdx, 0, static_cast<int>(kThemes.size()) - 1)];

    if (applyColors && editorLayer) {
        setChannelColor(editorLayer, 1, theme.block, false);
        setChannelColor(editorLayer, 2, theme.inner, false);
        setChannelColor(editorLayer, 3, theme.trim, false);
        setChannelColor(editorLayer, 4, theme.accent, false);
        setChannelColor(editorLayer, 5, theme.shadow, false);

        setChannelColor(editorLayer, 1000, theme.bg, false);
        setChannelColor(editorLayer, 1001, theme.ground1, false);
        setChannelColor(editorLayer, 1002, theme.line, false);
        setChannelColor(editorLayer, 1003, theme.trim, false);
        setChannelColor(editorLayer, 1004, theme.block, false);
        setChannelColor(editorLayer, 1007, blendColor(theme.bg, theme.accent, 0.25f), false);
        setChannelColor(editorLayer, 1009, theme.ground2, false);
        setChannelColor(editorLayer, 1013, blendColor(theme.bg, theme.ground1, 0.35f), false);
        setChannelColor(editorLayer, 1014, blendColor(theme.bg, theme.ground2, 0.45f), false);
    }

    std::vector<SolidInfo> solids;
    std::unordered_map<CellKey, std::vector<size_t>, CellKeyHash> grid;
    std::vector<GameObject*> spikes;
    std::vector<GameObject*> saws;
    std::vector<GameObject*> slopes;

    for (auto* obj : CCArrayExt<GameObject*>(selectedObjs)) {
        if (!obj) continue;
        if (obj->m_objectID == 31) continue; // Start Pos

        if (obj->m_objectType == GameObjectType::Solid) {
            CCPoint pos = obj->getPosition();
            float sx = std::max(0.15f, std::abs(obj->getScaleX()));
            float sy = std::max(0.15f, std::abs(obj->getScaleY()));
            float r = obj->getRotation();

            size_t idx = solids.size();
            solids.push_back({pos.x, pos.y, r, sx, sy});
            CellKey key{
                static_cast<int>(std::floor(pos.x / 30.f)),
                static_cast<int>(std::floor(pos.y / 30.f))
            };
            grid[key].push_back(idx);
        } else if (obj->m_objectType == GameObjectType::Slope) {
            slopes.push_back(obj);
        } else if (obj->m_objectType == GameObjectType::Hazard || obj->m_objectType == GameObjectType::AnimatedHazard) {
            if (isSawObject(obj)) saws.push_back(obj);
            else spikes.push_back(obj);
        }
    }

    counts.blocks = static_cast<int>(solids.size());
    counts.spikes = static_cast<int>(spikes.size());
    counts.saws = static_cast<int>(saws.size());
    counts.slopes = static_cast<int>(slopes.size());

    if (solids.empty() && spikes.empty() && saws.empty() && slopes.empty()) return "";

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
    std::string result;
    result.reserve(solids.size() * 480 + spikes.size() * 1400 + slopes.size() * 1200 + saws.size() * 600);

    // 1. Blocks (Auto-Tile)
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

        result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, by0, by1, 3, 10, 1);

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
                if (!hasLeft) {
                    float ly0 = hasBottom ? -15.45f : -10.5f;
                    float ly1 = hasTop ? 15.45f : 9.2f;
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -12.4f, ly0, ly1, 3, 15, 2);
                }
                if (!hasRight) {
                    float ry0 = hasBottom ? -15.45f : -10.5f;
                    float ry1 = hasTop ? 15.45f : 9.2f;
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 12.4f, 15.0f, ry0, ry1, 3, 15, 2);
                }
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
                if (!hasBottom)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, -15.0f, -12.6f, 3, 17, 3);
                if (!hasLeft)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -12.6f, by0, by1, 3, 16, 3);
                if (!hasRight)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 12.6f, 15.0f, by0, by1, 3, 16, 3);
                if (!hasTop && !hasLeft)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -11.5f, -7.8f, 7.8f, 11.5f, 3, 20, 4);
                if (!hasTop && !hasRight)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 7.8f, 11.5f, 7.8f, 11.5f, 3, 20, 4);
                if (!hasBottom && !hasLeft)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -11.5f, -7.8f, -11.5f, -7.8f, 3, 20, 4);
                if (!hasBottom && !hasRight)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 7.8f, 11.5f, -11.5f, -7.8f, 3, 20, 4);
                break;
            case DecoPattern::Tech: {
                float px0 = hasLeft ? -15.45f : -11.6f;
                float px1 = hasRight ? 15.45f : 11.6f;
                float py0 = hasBottom ? -15.45f : -11.6f;
                float py1 = hasTop ? 15.45f : 11.6f;
                result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, px0, px1, py0, py1, 3, 12, 2);
                if (!hasTop)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 12.8f, 15.0f, 3, 18, 3);
                if (!hasBottom)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, -15.0f, -12.8f, 3, 18, 3);
                if (!hasLeft)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -12.8f, by0, by1, 3, 18, 3);
                if (!hasRight)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 12.8f, 15.0f, by0, by1, 3, 18, 3);
                if (checker) {
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, 7.2f, 3, 19, 3);
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.sx, b.sy, 0.f, 0.f, 3.6f, 3, 20, 4);
                } else {
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -5.0f, 5.0f, -1.0f, 1.0f, 3, 19, 3);
                }
                break;
            }
            case DecoPattern::Shadow:
                if (!hasTop)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, bx0, bx1, 12.6f, 15.0f, 3, 18, 4);
                if (!hasLeft)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, -15.0f, -13.0f, by0, by1, 3, 16, 3);
                if (!hasRight)
                    result += makeRectLocal(b.x, b.y, b.rot, b.sx, b.sy, 13.0f, 15.0f, by0, by1, 3, 16, 3);
                break;
        }
    }

    auto extractSize = [](GameObject* obj) -> CCSize {
        float sx = std::max(0.15f, std::abs(obj->getScaleX()));
        float sy = std::max(0.15f, std::abs(obj->getScaleY()));
        CCSize sz = obj->getContentSize();
        float w = (sz.width >= 4.f) ? sz.width * sx : 30.f * sx;
        float h = (sz.height >= 4.f) ? sz.height * sy : 30.f * sy;
        return {w, h};
    };

    // 2. Slopes
    for (auto* obj : slopes) {
        CCPoint pos = obj->getPosition();
        CCSize sz = extractSize(obj);
        ObjTransform tr{pos.x, pos.y, obj->getRotation(), obj->isFlipX(), obj->isFlipY()};
        appendSlopeDeco(result, tr, sz.width, sz.height, pattern, drawShadow);
        if (hideOri) obj->m_isHide = true;
    }

    // 3. Spikes
    for (auto* obj : spikes) {
        CCPoint pos = obj->getPosition();
        CCSize sz = extractSize(obj);
        ObjTransform tr{pos.x, pos.y, obj->getRotation(), obj->isFlipX(), obj->isFlipY()};
        appendSpikeDeco(result, tr, sz.width, sz.height, pattern, drawShadow);
        if (hideOri) obj->m_isHide = true;
    }

    // 4. Saws (Gergaji)
    for (auto* obj : saws) {
        CCPoint pos = obj->getPosition();
        CCSize sz = extractSize(obj);
        float radius = std::max(sz.width, sz.height) * 0.5f;
        ObjTransform tr{pos.x, pos.y, obj->getRotation(), obj->isFlipX(), obj->isFlipY()};
        appendSawDeco(result, tr, radius, pattern, drawShadow);
        if (hideOri) obj->m_isHide = true;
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
    bool m_autoColor = true;
    bool m_addShadow = false;
    bool m_hideOri = true;

    std::array<CCScale9Sprite*, 6> m_patternBorders{};
    std::array<CCScale9Sprite*, 6> m_patternBgs{};
    std::array<CCScale9Sprite*, 8> m_themeBorders{};

    CCNode* m_previewCanvas = nullptr;
    CCLayerColor* m_accentLine = nullptr;
    CCScale9Sprite* m_applyBg = nullptr;
    CCLabelBMFont* m_previewThemeLbl = nullptr;
    CCLabelBMFont* m_previewPatternLbl = nullptr;

    CCLabelBMFont* m_colorToggleLbl = nullptr;
    CCScale9Sprite* m_colorToggleBg = nullptr;
    CCLabelBMFont* m_shadowToggleLbl = nullptr;
    CCScale9Sprite* m_shadowToggleBg = nullptr;
    CCLabelBMFont* m_hideToggleLbl = nullptr;
    CCScale9Sprite* m_hideToggleBg = nullptr;

    bool init(EditorUI* editorUI) {
        if (!Popup::init(446.f, 260.f)) return false;
        m_editorUI = editorUI;

        if (m_bgSprite) {
            m_bgSprite->setColor({20, 22, 34});
        }
        this->setTitle("Vox Auto Deco v4");

        auto size = m_mainLayer->getContentSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu, 10);

        auto sub = CCLabelBMFont::create("Blok • Spike • Saw • Slope  |  Layer 1  |  Group 99", "chatFont.fnt");
        sub->setScale(0.50f);
        sub->setColor({160, 172, 205});
        sub->setPosition({size.width * 0.5f, 223.f});
        m_mainLayer->addChild(sub);

        m_accentLine = makeRectNode(18.f, 212.f, 410.f, 1.5f, kThemes[0].accent, 210);
        m_mainLayer->addChild(m_accentLine);

        auto lblPat = CCLabelBMFont::create("DESAIN", "bigFont.fnt");
        lblPat->setScale(0.28f);
        lblPat->setAnchorPoint({0.f, 0.5f});
        lblPat->setColor({195, 206, 232});
        lblPat->setPosition({19.f, 199.f});
        m_mainLayer->addChild(lblPat);

        const float patXs[3] = {59.f, 147.f, 235.f};
        const float patYs[2] = {177.f, 144.f};
        for (int i = 0; i < 6; ++i) {
            float w = 82.f, h = 27.f;
            auto card = CCNode::create();
            card->setContentSize({w, h});
            card->setAnchorPoint({0.5f, 0.5f});

            auto border = CCScale9Sprite::create("square02b_001.png");
            border->setContentSize({(w + 3.2f) * 2.f, (h + 3.2f) * 2.f});
            border->setScale(0.5f);
            border->setPosition({w * 0.5f, h * 0.5f});
            card->addChild(border, 0);

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setPosition({w * 0.5f, h * 0.5f});
            card->addChild(bg, 1);

            auto lbl = CCLabelBMFont::create(kPatternShort[i], "bigFont.fnt");
            lbl->setScale(0.28f);
            lbl->setColor({235, 240, 255});
            lbl->setPosition({w * 0.5f, h * 0.5f + 0.5f});
            card->addChild(lbl, 2);

            m_patternBorders[i] = border;
            m_patternBgs[i] = bg;

            auto btn = CCMenuItemSpriteExtra::create(card, this, menu_selector(AutoDecoPopup::onSelectPattern));
            btn->setTag(i);
            btn->setPosition({patXs[i % 3], patYs[i / 3]});
            menu->addChild(btn);
        }

        auto lblCol = CCLabelBMFont::create("PALET WARNA", "bigFont.fnt");
        lblCol->setScale(0.28f);
        lblCol->setAnchorPoint({0.f, 0.5f});
        lblCol->setColor({195, 206, 232});
        lblCol->setPosition({19.f, 118.f});
        m_mainLayer->addChild(lblCol);

        const float colXs[4] = {48.f, 114.f, 180.f, 246.f};
        const float colYs[2] = {94.f, 58.f};
        for (int i = 0; i < 8; ++i) {
            float w = 60.f, h = 30.f;
            auto card = CCNode::create();
            card->setContentSize({w, h});
            card->setAnchorPoint({0.5f, 0.5f});

            auto border = CCScale9Sprite::create("square02b_001.png");
            border->setContentSize({(w + 3.2f) * 2.f, (h + 3.2f) * 2.f});
            border->setScale(0.5f);
            border->setPosition({w * 0.5f, h * 0.5f});
            card->addChild(border, 0);

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setColor({32, 35, 52});
            bg->setPosition({w * 0.5f, h * 0.5f});
            card->addChild(bg, 1);

            card->addChild(makeRectNode(7.f, 15.f, 15.f, 10.f, kThemes[i].bg), 2);
            card->addChild(makeRectNode(22.5f, 15.f, 15.f, 10.f, kThemes[i].block), 2);
            card->addChild(makeRectNode(38.f, 15.f, 15.f, 10.f, kThemes[i].accent), 2);

            auto nameLbl = CCLabelBMFont::create(kThemes[i].shortName, "chatFont.fnt");
            nameLbl->setScale(0.45f);
            nameLbl->setColor({228, 234, 250});
            nameLbl->setPosition({w * 0.5f, 8.f});
            card->addChild(nameLbl, 2);

            m_themeBorders[i] = border;

            auto btn = CCMenuItemSpriteExtra::create(card, this, menu_selector(AutoDecoPopup::onSelectTheme));
            btn->setTag(i);
            btn->setPosition({colXs[i % 4], colYs[i / 4]});
            menu->addChild(btn);
        }

        // Right Column: Live Preview Card
        auto previewPanel = makeRoundedPanel(140.f, 162.f, {28, 31, 46}, 245, {68, 76, 108}, 220, 1.5f);
        previewPanel->setPosition({358.f, 124.f});
        m_mainLayer->addChild(previewPanel);

        auto pvHdr = CCLabelBMFont::create("LIVE PREVIEW", "bigFont.fnt");
        pvHdr->setScale(0.24f);
        pvHdr->setColor({175, 186, 218});
        pvHdr->setPosition({70.f, 150.f});
        previewPanel->addChild(pvHdr, 3);

        m_previewCanvas = CCNode::create();
        m_previewCanvas->setContentSize({120.f, 96.f});
        m_previewCanvas->setPosition({10.f, 44.f});
        previewPanel->addChild(m_previewCanvas, 3);

        m_previewThemeLbl = CCLabelBMFont::create("", "goldFont.fnt");
        m_previewThemeLbl->setScale(0.42f);
        m_previewThemeLbl->setPosition({70.f, 29.f});
        previewPanel->addChild(m_previewThemeLbl, 3);

        m_previewPatternLbl = CCLabelBMFont::create("", "chatFont.fnt");
        m_previewPatternLbl->setScale(0.50f);
        m_previewPatternLbl->setColor({195, 208, 236});
        m_previewPatternLbl->setPosition({70.f, 15.f});
        previewPanel->addChild(m_previewPatternLbl, 3);

        // Bottom Bar Toggles & Apply Button
        auto makeToggleBtn = [&](float w, float cx, const char* txt, SEL_MenuHandler cb, CCScale9Sprite*& outBg, CCLabelBMFont*& outLbl) {
            float h = 26.f;
            auto node = CCNode::create();
            node->setContentSize({w, h});
            node->setAnchorPoint({0.5f, 0.5f});

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setPosition({w * 0.5f, h * 0.5f});
            node->addChild(bg, 0);

            auto lbl = CCLabelBMFont::create(txt, "bigFont.fnt");
            lbl->setScale(0.22f);
            lbl->setPosition({w * 0.5f, h * 0.5f + 0.5f});
            node->addChild(lbl, 1);

            outBg = bg;
            outLbl = lbl;

            auto btn = CCMenuItemSpriteExtra::create(node, this, cb);
            btn->setPosition({cx, 22.f});
            menu->addChild(btn);
        };

        makeToggleBtn(82.f, 59.f, "Warna: ON", menu_selector(AutoDecoPopup::onToggleColor), m_colorToggleBg, m_colorToggleLbl);
        makeToggleBtn(82.f, 149.f, "Shadow: OFF", menu_selector(AutoDecoPopup::onToggleShadow), m_shadowToggleBg, m_shadowToggleLbl);
        makeToggleBtn(88.f, 242.f, "Hide Ori: ON", menu_selector(AutoDecoPopup::onToggleHideOri), m_hideToggleBg, m_hideToggleLbl);

        {
            float w = 134.f, h = 28.f;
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
            lbl->setColor({18, 22, 34});
            lbl->setPosition({w * 0.5f, h * 0.5f + 0.5f});
            node->addChild(lbl, 1);

            m_applyBg = bg;

            auto btn = CCMenuItemSpriteExtra::create(node, this, menu_selector(AutoDecoPopup::onApplyDeco));
            btn->setPosition({361.f, 22.f});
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
            parent->addChild(makeRectNode(x + bx0 + 2.8f, y + by0 - 3.0f, bx1 - bx0, by1 - by0, t.shadow), 1);
        }

        parent->addChild(makeRectNode(x + bx0, y + by0, bx1 - bx0, by1 - by0, t.block), 3);

        switch (m_pattern) {
            case DecoPattern::Lineless: break;
            case DecoPattern::BevelCap:
                if (!hasTop) {
                    parent->addChild(makeRectNode(x + bx0, y + sz - 5.8f * sc, bx1 - bx0, 5.8f * sc, t.trim), 5);
                    parent->addChild(makeRectNode(x + bx0, y + sz - 2.0f * sc, bx1 - bx0, 2.0f * sc, t.accent), 6);
                }
                if (!hasBottom) parent->addChild(makeRectNode(x + bx0, y, bx1 - bx0, 4.5f * sc, t.shadow), 5);
                if (!hasLeft) parent->addChild(makeRectNode(x, y, 2.6f * sc, sz, t.inner), 4);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.6f * sc, y, 2.6f * sc, sz, t.inner), 4);
                break;
            case DecoPattern::Layer3D: {
                float px0 = hasLeft ? bx0 : 4.8f * sc;
                float px1 = hasRight ? bx1 : sz - 4.8f * sc;
                float py0 = hasBottom ? by0 : 4.8f * sc;
                float py1 = hasTop ? by1 : sz - 4.8f * sc;
                parent->addChild(makeRectNode(x + px0, y + py0, px1 - px0, py1 - py0, t.inner), 4);
                if (!hasTop) {
                    parent->addChild(makeRectNode(x + px0, y + sz - 6.8f * sc, px1 - px0, 2.2f * sc, t.trim), 5);
                    parent->addChild(makeRectNode(x + bx0, y + sz - 2.0f * sc, bx1 - bx0, 2.0f * sc, t.accent), 6);
                }
                if (!hasBottom) parent->addChild(makeRectNode(x + px0, y + 4.8f * sc, px1 - px0, 2.2f * sc, t.shadow), 5);
                if (!hasLeft) parent->addChild(makeRectNode(x + 4.8f * sc, y + py0, 2.2f * sc, py1 - py0, t.trim), 5);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 7.0f * sc, y + py0, 2.2f * sc, py1 - py0, t.trim), 5);
                break;
            }
            case DecoPattern::Stripe:
                if (checker) parent->addChild(makeRectNode(x + bx0, y + by0, bx1 - bx0, by1 - by0, t.inner), 4);
                if (!hasTop) {
                    parent->addChild(makeRectNode(x + bx0, y + sz - 2.8f * sc, bx1 - bx0, 2.8f * sc, t.accent), 6);
                    parent->addChild(makeRectNode(x + bx0, y + sz - 7.0f * sc, bx1 - bx0, 1.8f * sc, t.trim), 5);
                }
                if (!hasBottom) parent->addChild(makeRectNode(x + bx0, y, bx1 - bx0, 2.4f * sc, t.trim), 5);
                if (!hasLeft) parent->addChild(makeRectNode(x, y + by0, 2.4f * sc, by1 - by0, t.trim), 5);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.4f * sc, y + by0, 2.4f * sc, by1 - by0, t.trim), 5);
                break;
            case DecoPattern::Tech: {
                float px0 = hasLeft ? bx0 : 3.4f * sc;
                float px1 = hasRight ? bx1 : sz - 3.4f * sc;
                float py0 = hasBottom ? by0 : 3.4f * sc;
                float py1 = hasTop ? by1 : sz - 3.4f * sc;
                parent->addChild(makeRectNode(x + px0, y + py0, px1 - px0, py1 - py0, t.inner), 4);
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.2f * sc, bx1 - bx0, 2.2f * sc, t.trim), 6);
                if (!hasBottom) parent->addChild(makeRectNode(x + bx0, y, bx1 - bx0, 2.2f * sc, t.trim), 6);
                if (!hasLeft) parent->addChild(makeRectNode(x, y + by0, 2.2f * sc, by1 - by0, t.trim), 6);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.2f * sc, y + by0, 2.2f * sc, by1 - by0, t.trim), 6);
                if (checker) {
                    parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, 7.2f * sc, 7.2f * sc, 45.f, t.trim), 7);
                    parent->addChild(makeRotRectNode(x + sz * 0.5f, y + sz * 0.5f, 3.6f * sc, 3.6f * sc, 45.f, t.accent), 8);
                } else {
                    parent->addChild(makeRectNode(x + sz * 0.5f - 5.f * sc, y + sz * 0.5f - 1.f * sc, 10.f * sc, 2.f * sc, t.trim), 7);
                }
                break;
            }
            case DecoPattern::Shadow:
                if (!hasTop) parent->addChild(makeRectNode(x + bx0, y + sz - 2.4f * sc, bx1 - bx0, 2.4f * sc, t.accent), 6);
                if (!hasLeft) parent->addChild(makeRectNode(x, y + by0, 2.0f * sc, by1 - by0, t.trim), 5);
                if (!hasRight) parent->addChild(makeRectNode(x + sz - 2.0f * sc, y + by0, 2.0f * sc, by1 - by0, t.trim), 5);
                break;
        }
    }

    void drawMiniSpike(CCNode* parent, float cx, float baseY, float sz, const DecoTheme& t) {
        int strips = 10;
        float dy = sz / static_cast<float>(strips);
        bool drawSh = m_addShadow || (m_pattern == DecoPattern::Shadow);
        for (int i = 0; i < strips - 1; ++i) {
            float y0 = i * dy;
            float y1 = y0 + dy;
            float hw = (sz * 0.5f) * ((sz - y1) / sz);
            if (drawSh) {
                parent->addChild(makeRectNode(cx - hw + 2.5f, baseY + y0 - 2.5f, hw * 2.f, dy + 0.3f, t.shadow), 2);
            }
            ccColor3B col = (m_pattern == DecoPattern::Stripe && (i % 3 == 1)) ? t.inner : t.block;
            parent->addChild(makeRectNode(cx - hw, baseY + y0, hw * 2.f, dy + 0.3f, col), 5);
        }
        bool isLineless = (m_pattern == DecoPattern::Lineless);
        float len = std::sqrt((sz * 0.5f) * (sz * 0.5f) + sz * sz);
        float deg = std::atan2(sz * 0.5f, sz) * kRadToDeg;
        ccColor3B leftC = isLineless ? t.block : ((m_pattern == DecoPattern::BevelCap || m_pattern == DecoPattern::Shadow) ? t.accent : t.trim);
        ccColor3B rightC = isLineless ? t.block : t.trim;
        float bt = isLineless ? 1.4f : 1.9f;
        parent->addChild(makeRotRectNode(cx - sz * 0.23f, baseY + sz * 0.48f, bt, len * 0.94f, deg, leftC), 6);
        parent->addChild(makeRotRectNode(cx + sz * 0.23f, baseY + sz * 0.48f, bt, len * 0.94f, -deg, rightC), 6);
    }

    void drawMiniSlopeRightDesc(CCNode* parent, float x, float y, float sz, const DecoTheme& t) {
        // Slopes down from top-left (x, y+sz) to bottom-right (x+sz, y)
        int strips = 10;
        float dy = sz / static_cast<float>(strips);
        bool drawSh = m_addShadow || (m_pattern == DecoPattern::Shadow);
        for (int i = 0; i < strips - 1; ++i) {
            float y0 = i * dy;
            float y1 = y0 + dy;
            float sw = sz * ((sz - y1) / sz);
            if (drawSh) {
                parent->addChild(makeRectNode(x + 2.5f, y + y0 - 2.5f, sw, dy + 0.3f, t.shadow), 2);
            }
            ccColor3B col = (m_pattern == DecoPattern::Stripe && (i % 3 == 1)) ? t.inner : t.block;
            parent->addChild(makeRectNode(x, y + y0, sw, dy + 0.3f, col), 4);
        }
        bool isLineless = (m_pattern == DecoPattern::Lineless);
        float len = sz * 1.4142f;
        parent->addChild(makeRotRectNode(x + sz * 0.47f, y + sz * 0.47f, len * 0.96f, isLineless ? 2.0f : 2.8f, 45.f, isLineless ? t.block : t.trim), 6);
        if (!isLineless) {
            parent->addChild(makeRotRectNode(x + sz * 0.48f, y + sz * 0.49f, len * 0.96f, 1.3f, 45.f, t.accent), 7);
        }
    }

    void drawMiniSaw(CCNode* parent, float cx, float cy, float radius, const DecoTheme& t) {
        float outerSq = radius * 1.4142f;
        bool drawSh = m_addShadow || (m_pattern == DecoPattern::Shadow);
        if (drawSh) {
            for (int i = 0; i < 3; ++i)
                parent->addChild(makeRotRectNode(cx + 2.5f, cy - 2.8f, outerSq, outerSq, i * 30.f, t.shadow), 1);
        }
        if (m_pattern == DecoPattern::Lineless) {
            for (int i = 0; i < 3; ++i)
                parent->addChild(makeRotRectNode(cx, cy, outerSq, outerSq, i * 30.f, t.block), 5);
        } else if (m_pattern == DecoPattern::Tech) {
            for (int i = 0; i < 2; ++i)
                parent->addChild(makeRotRectNode(cx, cy, outerSq, outerSq, i * 45.f, t.trim), 5);
            for (int i = 0; i < 2; ++i)
                parent->addChild(makeRotRectNode(cx, cy, outerSq * 0.78f, outerSq * 0.78f, 22.5f + i * 45.f, t.block), 6);
            parent->addChild(makeRotRectNode(cx, cy, outerSq * 0.45f, outerSq * 0.45f, 0.f, t.inner), 7);
            parent->addChild(makeRotRectNode(cx, cy, outerSq * 0.22f, outerSq * 0.22f, 45.f, t.accent), 8);
        } else {
            int n = (m_pattern == DecoPattern::Layer3D) ? 4 : 3;
            float step = 90.f / static_cast<float>(n);
            for (int i = 0; i < n; ++i)
                parent->addChild(makeRotRectNode(cx, cy, outerSq, outerSq, i * step, (m_pattern == DecoPattern::Stripe && i == 1) ? t.inner : t.trim), 5);
            for (int i = 0; i < n; ++i)
                parent->addChild(makeRotRectNode(cx, cy, outerSq * 0.80f, outerSq * 0.80f, i * step, t.block), 6);
            parent->addChild(makeRotRectNode(cx, cy, outerSq * 0.45f, outerSq * 0.45f, 0.f, t.inner), 7);
            parent->addChild(makeRotRectNode(cx, cy, outerSq * 0.22f, outerSq * 0.22f, 45.f, t.accent), 8);
        }
    }

    void refreshUI() {
        const auto& theme = kThemes[m_themeIdx];
        int patIdx = static_cast<int>(m_pattern);

        if (m_accentLine) m_accentLine->setColor(theme.accent);
        if (m_applyBg) m_applyBg->setColor(theme.accent);

        for (int i = 0; i < 6; ++i) {
            bool active = (i == patIdx);
            m_patternBorders[i]->setColor(active ? theme.accent : ccColor3B{55, 62, 88});
            m_patternBgs[i]->setColor(active ? blendColor({32, 35, 52}, theme.trim, 0.35f) : ccColor3B{32, 35, 52});
        }
        for (int i = 0; i < 8; ++i) {
            bool active = (i == m_themeIdx);
            m_themeBorders[i]->setColor(active ? kThemes[i].accent : ccColor3B{55, 62, 88});
        }

        m_colorToggleLbl->setString(m_autoColor ? "Warna: ON" : "Warna: OFF");
        m_colorToggleBg->setColor(m_autoColor ? ccColor3B{46, 118, 92} : ccColor3B{52, 56, 74});

        m_shadowToggleLbl->setString(m_addShadow ? "Shadow: ON" : "Shadow: OFF");
        m_shadowToggleBg->setColor(m_addShadow ? ccColor3B{88, 62, 148} : ccColor3B{52, 56, 74});

        m_hideToggleLbl->setString(m_hideOri ? "Hide Ori: ON" : "Hide Ori: OFF");
        m_hideToggleBg->setColor(m_hideOri ? ccColor3B{58, 102, 162} : ccColor3B{52, 56, 74});

        m_previewThemeLbl->setString(theme.fullName);
        m_previewPatternLbl->setString(kPatternFull[patIdx]);

        // Redraw live preview: L-Block + Slope + Spike + Saw
        m_previewCanvas->removeAllChildren();
        m_previewCanvas->addChild(makeRectNode(0.f, 0.f, 120.f, 96.f, theme.bg), 0);
        m_previewCanvas->addChild(makeRectNode(0.f, 0.f, 120.f, 9.f, theme.ground2), 1);
        m_previewCanvas->addChild(makeRectNode(0.f, 9.f, 120.f, 11.f, theme.ground1), 1);
        m_previewCanvas->addChild(makeRectNode(0.f, 20.f, 120.f, 1.5f, theme.line), 2);

        const float sz = 20.f;
        drawMiniBlock(m_previewCanvas, 10.f, 21.5f, sz, true, true, false, true, true, theme);
        drawMiniBlock(m_previewCanvas, 10.f, 41.5f, sz, false, true, false, false, false, theme);
        drawMiniBlock(m_previewCanvas, 30.f, 21.5f, sz, false, true, true, true, false, theme);
        drawMiniSlopeRightDesc(m_previewCanvas, 50.f, 21.5f, sz, theme);
        drawMiniSpike(m_previewCanvas, 20.f, 61.5f, 18.f, theme);
        drawMiniSpike(m_previewCanvas, 84.f, 21.5f, 18.f, theme);
        drawMiniSaw(m_previewCanvas, 92.f, 68.f, 15.f, theme);
    }

    void onSelectPattern(CCObject* sender) {
        m_pattern = static_cast<DecoPattern>(std::clamp(sender->getTag(), 0, 5));
        this->refreshUI();
    }

    void onSelectTheme(CCObject* sender) {
        m_themeIdx = std::clamp(sender->getTag(), 0, 7);
        this->refreshUI();
    }

    void onToggleColor(CCObject*) {
        m_autoColor = !m_autoColor;
        this->refreshUI();
    }

    void onToggleShadow(CCObject*) {
        m_addShadow = !m_addShadow;
        this->refreshUI();
    }

    void onToggleHideOri(CCObject*) {
        m_hideOri = !m_hideOri;
        this->refreshUI();
    }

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
            m_autoColor, m_addShadow, m_hideOri, counts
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

            Notification::create(summary, NotificationIcon::Success)->show();
        } else if (m_autoColor) {
            Notification::create("Palet BG & Ground diupdate!", NotificationIcon::Info)->show();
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
