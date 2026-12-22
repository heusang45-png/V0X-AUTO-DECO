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
    ccColor3B block;   // Col 1: Base block
    ccColor3B inner;   // Col 2: Inner panel / secondary tone
    ccColor3B trim;    // Col 3: Outer border / top cap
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

static std::string makeRectLocal(
    float cx, float cy, float rotDeg, float s,
    float x0, float x1, float y0, float y1,
    int zLayer, int zOrder, int colChannel
) {
    float w = (x1 - x0) * s;
    float h = (y1 - y0) * s;
    if (w <= 0.2f || h <= 0.2f) return "";

    float lx = (x0 + x1) * 0.5f * s;
    float ly = (y0 + y1) * 0.5f * s;

    float rad = rotDeg * 0.0174532925f;
    float c = std::cos(rad);
    float sn = std::sin(rad);

    // Rotasi GD searah jarum jam: +X -> (cos, -sin), +Y -> (sin, cos)
    float wx = cx + lx * c + ly * sn;
    float wy = cy - lx * sn + ly * c;

    return fmt::format(
        "1,211,2,{:.2f},3,{:.2f},6,{:.1f},20,1,21,{},24,{},25,{},128,{:.3f},129,{:.3f},57,99;",
        wx, wy, rotDeg, colChannel, zLayer, zOrder, w / 30.f, h / 30.f
    );
}

static std::string makeDiamondLocal(
    float cx, float cy, float rotDeg, float s,
    float lx, float ly, float size,
    int zLayer, int zOrder, int colChannel
) {
    float d = size * s;
    if (d <= 0.2f) return "";

    float rad = rotDeg * 0.0174532925f;
    float c = std::cos(rad);
    float sn = std::sin(rad);
    float wx = cx + (lx * s) * c + (ly * s) * sn;
    float wy = cy - (lx * s) * sn + (ly * s) * c;
    float sc = d / 30.f;

    return fmt::format(
        "1,211,2,{:.2f},3,{:.2f},6,{:.1f},20,1,21,{},24,{},25,{},128,{:.3f},129,{:.3f},57,99;",
        wx, wy, rotDeg + 45.f, colChannel, zLayer, zOrder, sc, sc
    );
}

struct SolidInfo {
    float x;
    float y;
    float rot;
    float scale;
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

static std::string buildAutoDecoString(
    CCArray* selectedObjs, DecoPattern pattern, int themeIdx,
    LevelEditorLayer* editorLayer, bool applyColors, bool addShadow, int& solidCount
) {
    solidCount = 0;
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

    for (auto* obj : CCArrayExt<GameObject*>(selectedObjs)) {
        if (!obj) continue;
        if (obj->m_objectID == 31) continue;
        if (obj->m_objectType != GameObjectType::Solid) continue;

        CCPoint pos = obj->getPosition();
        float s = std::max(0.15f, obj->getScale());
        float r = obj->getRotation();

        size_t idx = solids.size();
        solids.push_back({pos.x, pos.y, r, s});
        CellKey key{
            static_cast<int>(std::floor(pos.x / 30.f)),
            static_cast<int>(std::floor(pos.y / 30.f))
        };
        grid[key].push_back(idx);
    }

    solidCount = static_cast<int>(solids.size());
    if (solids.empty()) return "";

    auto hasNeighborAt = [&](const SolidInfo& cur, float lx, float ly) -> bool {
        float rad = cur.rot * 0.0174532925f;
        float c = std::cos(rad);
        float sn = std::sin(rad);
        float tx = cur.x + (lx * cur.scale) * c + (ly * cur.scale) * sn;
        float ty = cur.y - (lx * cur.scale) * sn + (ly * cur.scale) * c;
        float tol = 8.f * cur.scale;

        int cx = static_cast<int>(std::floor(tx / 30.f));
        int cy = static_cast<int>(std::floor(ty / 30.f));
        int radCells = std::clamp(static_cast<int>(std::ceil(cur.scale * 1.1f)), 1, 2);

        for (int dx = -radCells; dx <= radCells; ++dx) {
            for (int dy = -radCells; dy <= radCells; ++dy) {
                auto it = grid.find({cx + dx, cy + dy});
                if (it == grid.end()) continue;
                for (size_t ni : it->second) {
                    const auto& o = solids[ni];
                    if (std::abs(o.x - cur.x) < 1.f && std::abs(o.y - cur.y) < 1.f) continue;
                    if (std::abs(o.scale - cur.scale) > 0.25f) continue;
                    if (std::abs(o.x - tx) <= tol && std::abs(o.y - ty) <= tol) {
                        return true;
                    }
                }
            }
        }
        return false;
    };

    std::string result;
    result.reserve(solids.size() * 480);

    for (const auto& b : solids) {
        bool hasTop = hasNeighborAt(b, 0.f, 30.f);
        bool hasBottom = hasNeighborAt(b, 0.f, -30.f);
        bool hasLeft = hasNeighborAt(b, -30.f, 0.f);
        bool hasRight = hasNeighborAt(b, 30.f, 0.f);

        // Sedikit dilebarkan di sisi tersambung supaya nyatu mulus tanpa celah garis putih
        float bx0 = hasLeft ? -15.45f : -15.0f;
        float bx1 = hasRight ? 15.45f : 15.0f;
        float by0 = hasBottom ? -15.45f : -15.0f;
        float by1 = hasTop ? 15.45f : 15.0f;

        int gx = static_cast<int>(std::round(b.x / (30.f * b.scale)));
        int gy = static_cast<int>(std::round(b.y / (30.f * b.scale)));
        bool checker = ((gx + gy) & 1) == 0;

        bool drawShadow = addShadow || (pattern == DecoPattern::Shadow);
        if (drawShadow) {
            float sx0 = hasLeft ? -10.5f : -10.0f;
            float sx1 = hasRight ? 15.45f : 20.0f;
            float sy0 = hasBottom ? -15.45f : -20.5f;
            float sy1 = hasTop ? 10.5f : 10.0f;
            result += makeRectLocal(b.x, b.y, b.rot, b.scale, sx0, sx1, sy0, sy1, 1, 5, 5);
        }

        // Base block solid flat (zero hitbox)
        result += makeRectLocal(b.x, b.y, b.rot, b.scale, bx0, bx1, by0, by1, 3, 10, 1);

        switch (pattern) {
            case DecoPattern::Lineless: {
                break;
            }
            case DecoPattern::BevelCap: {
                if (!hasTop) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, bx0, bx1, 9.2f, 15.0f, 3, 16, 3);
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, bx0, bx1, 13.0f, 15.0f, 3, 18, 4);
                }
                if (!hasBottom) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, bx0, bx1, -15.0f, -10.5f, 3, 16, 5);
                }
                if (!hasLeft) {
                    float ly0 = hasBottom ? -15.45f : -10.5f;
                    float ly1 = hasTop ? 15.45f : 9.2f;
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, -15.0f, -12.4f, ly0, ly1, 3, 15, 2);
                }
                if (!hasRight) {
                    float ry0 = hasBottom ? -15.45f : -10.5f;
                    float ry1 = hasTop ? 15.45f : 9.2f;
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, 12.4f, 15.0f, ry0, ry1, 3, 15, 2);
                }
                break;
            }
            case DecoPattern::Layer3D: {
                float px0 = hasLeft ? -15.45f : -10.2f;
                float px1 = hasRight ? 15.45f : 10.2f;
                float py0 = hasBottom ? -15.45f : -10.2f;
                float py1 = hasTop ? 15.45f : 10.2f;
                result += makeRectLocal(b.x, b.y, b.rot, b.scale, px0, px1, py0, py1, 3, 12, 2);

                if (!hasTop) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, px0, px1, 8.2f, 10.4f, 3, 16, 3);
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, bx0, bx1, 13.0f, 15.0f, 3, 18, 4);
                }
                if (!hasBottom) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, px0, px1, -10.4f, -8.2f, 3, 16, 5);
                }
                if (!hasLeft) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, -10.4f, -8.2f, py0, py1, 3, 16, 3);
                }
                if (!hasRight) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, 8.2f, 10.4f, py0, py1, 3, 16, 3);
                }
                break;
            }
            case DecoPattern::Stripe: {
                if (checker) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, bx0, bx1, by0, by1, 3, 11, 2);
                }
                if (!hasTop) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, bx0, bx1, 12.2f, 15.0f, 3, 17, 4);
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, bx0, bx1, 8.0f, 9.8f, 3, 16, 3);
                }
                if (!hasBottom) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, bx0, bx1, -15.0f, -12.6f, 3, 17, 3);
                }
                if (!hasLeft) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, -15.0f, -12.6f, by0, by1, 3, 16, 3);
                }
                if (!hasRight) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, 12.6f, 15.0f, by0, by1, 3, 16, 3);
                }
                // Rivet kotak kecil hanya di sudut luar sejati
                if (!hasTop && !hasLeft)
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, -11.5f, -7.8f, 7.8f, 11.5f, 3, 20, 4);
                if (!hasTop && !hasRight)
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, 7.8f, 11.5f, 7.8f, 11.5f, 3, 20, 4);
                if (!hasBottom && !hasLeft)
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, -11.5f, -7.8f, -11.5f, -7.8f, 3, 20, 4);
                if (!hasBottom && !hasRight)
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, 7.8f, 11.5f, -11.5f, -7.8f, 3, 20, 4);
                break;
            }
            case DecoPattern::Tech: {
                float px0 = hasLeft ? -15.45f : -11.6f;
                float px1 = hasRight ? 15.45f : 11.6f;
                float py0 = hasBottom ? -15.45f : -11.6f;
                float py1 = hasTop ? 15.45f : 11.6f;
                result += makeRectLocal(b.x, b.y, b.rot, b.scale, px0, px1, py0, py1, 3, 12, 2);

                if (!hasTop) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, bx0, bx1, 12.8f, 15.0f, 3, 18, 3);
                }
                if (!hasBottom) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, bx0, bx1, -15.0f, -12.8f, 3, 18, 3);
                }
                if (!hasLeft) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, -15.0f, -12.8f, by0, by1, 3, 18, 3);
                }
                if (!hasRight) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, 12.8f, 15.0f, by0, by1, 3, 18, 3);
                }

                if (checker) {
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.scale, 0.f, 0.f, 7.2f, 3, 19, 3);
                    result += makeDiamondLocal(b.x, b.y, b.rot, b.scale, 0.f, 0.f, 3.6f, 3, 20, 4);
                } else {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, -5.0f, 5.0f, -1.0f, 1.0f, 3, 19, 3);
                }
                break;
            }
            case DecoPattern::Shadow: {
                if (!hasTop) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, bx0, bx1, 12.6f, 15.0f, 3, 18, 4);
                }
                if (!hasLeft) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, -15.0f, -13.0f, by0, by1, 3, 16, 3);
                }
                if (!hasRight) {
                    result += makeRectLocal(b.x, b.y, b.rot, b.scale, 13.0f, 15.0f, by0, by1, 3, 16, 3);
                }
                break;
            }
        }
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

class AutoDecoPopup : public geode::Popup {
protected:
    EditorUI* m_editorUI = nullptr;
    DecoPattern m_pattern = DecoPattern::Lineless;
    int m_themeIdx = 0;
    bool m_autoColor = true;
    bool m_addShadow = false;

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

    bool init(EditorUI* editorUI) {
        if (!Popup::init(446.f, 260.f)) return false;
        m_editorUI = editorUI;

        if (m_bgSprite) {
            m_bgSprite->setColor({20, 22, 34});
        }
        this->setTitle("Vox Auto Deco v3");

        auto size = m_mainLayer->getContentSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu, 10);

        auto sub = CCLabelBMFont::create("Auto-Tile  |  Layer 1  |  Group 99  |  Zero Hitbox", "chatFont.fnt");
        sub->setScale(0.50f);
        sub->setColor({160, 172, 205});
        sub->setPosition({size.width * 0.5f, 223.f});
        m_mainLayer->addChild(sub);

        m_accentLine = makeRectNode(18.f, 212.f, 410.f, 1.5f, kThemes[0].accent, 210);
        m_mainLayer->addChild(m_accentLine);

        // Label DESAIN BLOK
        auto lblPat = CCLabelBMFont::create("DESAIN BLOK", "bigFont.fnt");
        lblPat->setScale(0.28f);
        lblPat->setAnchorPoint({0.f, 0.5f});
        lblPat->setColor({195, 206, 232});
        lblPat->setPosition({19.f, 199.f});
        m_mainLayer->addChild(lblPat);

        // 2x3 Pattern Cards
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

        // Label PALET WARNA
        auto lblCol = CCLabelBMFont::create("PALET WARNA", "bigFont.fnt");
        lblCol->setScale(0.28f);
        lblCol->setAnchorPoint({0.f, 0.5f});
        lblCol->setColor({195, 206, 232});
        lblCol->setPosition({19.f, 118.f});
        m_mainLayer->addChild(lblCol);

        // 2x4 Color Palette Cards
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

            // 3 Swatch Mini Bars: BG | Block | Accent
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
        {
            float w = 114.f, h = 26.f;
            auto node = CCNode::create();
            node->setContentSize({w, h});
            node->setAnchorPoint({0.5f, 0.5f});

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setPosition({w * 0.5f, h * 0.5f});
            node->addChild(bg, 0);

            auto lbl = CCLabelBMFont::create("Auto Warna: ON", "bigFont.fnt");
            lbl->setScale(0.25f);
            lbl->setPosition({w * 0.5f, h * 0.5f + 0.5f});
            node->addChild(lbl, 1);

            m_colorToggleBg = bg;
            m_colorToggleLbl = lbl;

            auto btn = CCMenuItemSpriteExtra::create(node, this, menu_selector(AutoDecoPopup::onToggleColor));
            btn->setPosition({75.f, 22.f});
            menu->addChild(btn);
        }
        {
            float w = 96.f, h = 26.f;
            auto node = CCNode::create();
            node->setContentSize({w, h});
            node->setAnchorPoint({0.5f, 0.5f});

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setPosition({w * 0.5f, h * 0.5f});
            node->addChild(bg, 0);

            auto lbl = CCLabelBMFont::create("Shadow: OFF", "bigFont.fnt");
            lbl->setScale(0.25f);
            lbl->setPosition({w * 0.5f, h * 0.5f + 0.5f});
            node->addChild(lbl, 1);

            m_shadowToggleBg = bg;
            m_shadowToggleLbl = lbl;

            auto btn = CCMenuItemSpriteExtra::create(node, this, menu_selector(AutoDecoPopup::onToggleShadow));
            btn->setPosition({192.f, 22.f});
            menu->addChild(btn);
        }
        {
            float w = 158.f, h = 28.f;
            auto node = CCNode::create();
            node->setContentSize({w, h});
            node->setAnchorPoint({0.5f, 0.5f});

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({w * 2.f, h * 2.f});
            bg->setScale(0.5f);
            bg->setPosition({w * 0.5f, h * 0.5f});
            node->addChild(bg, 0);

            auto lbl = CCLabelBMFont::create("TERAPKAN DECO", "bigFont.fnt");
            lbl->setScale(0.32f);
            lbl->setColor({18, 22, 34});
            lbl->setPosition({w * 0.5f, h * 0.5f + 0.5f});
            node->addChild(lbl, 1);

            m_applyBg = bg;

            auto btn = CCMenuItemSpriteExtra::create(node, this, menu_selector(AutoDecoPopup::onApplyDeco));
            btn->setPosition({349.f, 22.f});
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
            float sx0 = hasLeft ? bx0 : 4.f * sc;
            float sx1 = hasRight ? bx1 : sz + 4.5f * sc;
            float sy0 = hasBottom ? by0 : -5.f * sc;
            float sy1 = hasTop ? by1 : sz - 4.f * sc;
            parent->addChild(makeRectNode(x + sx0, y + sy0, sx1 - sx0, sy1 - sy0, t.shadow), 1);
        }

        parent->addChild(makeRectNode(x + bx0, y + by0, bx1 - bx0, by1 - by0, t.block), 3);

        switch (m_pattern) {
            case DecoPattern::Lineless:
                break;
            case DecoPattern::BevelCap:
                if (!hasTop) {
                    parent->addChild(makeRectNode(x + bx0, y + sz - 5.8f * sc, bx1 - bx0, 5.8f * sc, t.trim), 5);
                    parent->addChild(makeRectNode(x + bx0, y + sz - 2.0f * sc, bx1 - bx0, 2.0f * sc, t.accent), 6);
                }
                if (!hasBottom) {
                    parent->addChild(makeRectNode(x + bx0, y, bx1 - bx0, 4.5f * sc, t.shadow), 5);
                }
                if (!hasLeft)
                    parent->addChild(makeRectNode(x, y, 2.6f * sc, sz, t.inner), 4);
                if (!hasRight)
                    parent->addChild(makeRectNode(x + sz - 2.6f * sc, y, 2.6f * sc, sz, t.inner), 4);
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
                if (!hasBottom)
                    parent->addChild(makeRectNode(x + px0, y + 4.8f * sc, px1 - px0, 2.2f * sc, t.shadow), 5);
                if (!hasLeft)
                    parent->addChild(makeRectNode(x + 4.8f * sc, y + py0, 2.2f * sc, py1 - py0, t.trim), 5);
                if (!hasRight)
                    parent->addChild(makeRectNode(x + sz - 7.0f * sc, y + py0, 2.2f * sc, py1 - py0, t.trim), 5);
                break;
            }
            case DecoPattern::Stripe:
                if (checker)
                    parent->addChild(makeRectNode(x + bx0, y + by0, bx1 - bx0, by1 - by0, t.inner), 4);
                if (!hasTop) {
                    parent->addChild(makeRectNode(x + bx0, y + sz - 2.8f * sc, bx1 - bx0, 2.8f * sc, t.accent), 6);
                    parent->addChild(makeRectNode(x + bx0, y + sz - 7.0f * sc, bx1 - bx0, 1.8f * sc, t.trim), 5);
                }
                if (!hasBottom)
                    parent->addChild(makeRectNode(x + bx0, y, bx1 - bx0, 2.4f * sc, t.trim), 5);
                if (!hasLeft)
                    parent->addChild(makeRectNode(x, y + by0, 2.4f * sc, by1 - by0, t.trim), 5);
                if (!hasRight)
                    parent->addChild(makeRectNode(x + sz - 2.4f * sc, y + by0, 2.4f * sc, by1 - by0, t.trim), 5);
                if (!hasTop && !hasLeft)
                    parent->addChild(makeRectNode(x + 3.5f * sc, y + sz - 7.2f * sc, 3.7f * sc, 3.7f * sc, t.accent), 7);
                if (!hasTop && !hasRight)
                    parent->addChild(makeRectNode(x + sz - 7.2f * sc, y + sz - 7.2f * sc, 3.7f * sc, 3.7f * sc, t.accent), 7);
                if (!hasBottom && !hasLeft)
                    parent->addChild(makeRectNode(x + 3.5f * sc, y + 3.5f * sc, 3.7f * sc, 3.7f * sc, t.accent), 7);
                if (!hasBottom && !hasRight)
                    parent->addChild(makeRectNode(x + sz - 7.2f * sc, y + 3.5f * sc, 3.7f * sc, 3.7f * sc, t.accent), 7);
                break;
            case DecoPattern::Tech: {
                float px0 = hasLeft ? bx0 : 3.4f * sc;
                float px1 = hasRight ? bx1 : sz - 3.4f * sc;
                float py0 = hasBottom ? by0 : 3.4f * sc;
                float py1 = hasTop ? by1 : sz - 3.4f * sc;
                parent->addChild(makeRectNode(x + px0, y + py0, px1 - px0, py1 - py0, t.inner), 4);
                if (!hasTop)
                    parent->addChild(makeRectNode(x + bx0, y + sz - 2.2f * sc, bx1 - bx0, 2.2f * sc, t.trim), 6);
                if (!hasBottom)
                    parent->addChild(makeRectNode(x + bx0, y, bx1 - bx0, 2.2f * sc, t.trim), 6);
                if (!hasLeft)
                    parent->addChild(makeRectNode(x, y + by0, 2.2f * sc, by1 - by0, t.trim), 6);
                if (!hasRight)
                    parent->addChild(makeRectNode(x + sz - 2.2f * sc, y + by0, 2.2f * sc, by1 - by0, t.trim), 6);

                if (checker) {
                    auto d1 = CCLayerColor::create({t.trim.r, t.trim.g, t.trim.b, 255}, 7.2f * sc, 7.2f * sc);
                    d1->ignoreAnchorPointForPosition(false);
                    d1->setAnchorPoint({0.5f, 0.5f});
                    d1->setRotation(45.f);
                    d1->setPosition({x + sz * 0.5f, y + sz * 0.5f});
                    parent->addChild(d1, 7);

                    auto d2 = CCLayerColor::create({t.accent.r, t.accent.g, t.accent.b, 255}, 3.6f * sc, 3.6f * sc);
                    d2->ignoreAnchorPointForPosition(false);
                    d2->setAnchorPoint({0.5f, 0.5f});
                    d2->setRotation(45.f);
                    d2->setPosition({x + sz * 0.5f, y + sz * 0.5f});
                    parent->addChild(d2, 8);
                } else {
                    parent->addChild(makeRectNode(x + sz * 0.5f - 5.f * sc, y + sz * 0.5f - 1.f * sc, 10.f * sc, 2.f * sc, t.trim), 7);
                }
                break;
            }
            case DecoPattern::Shadow:
                if (!hasTop)
                    parent->addChild(makeRectNode(x + bx0, y + sz - 2.4f * sc, bx1 - bx0, 2.4f * sc, t.accent), 6);
                if (!hasLeft)
                    parent->addChild(makeRectNode(x, y + by0, 2.0f * sc, by1 - by0, t.trim), 5);
                if (!hasRight)
                    parent->addChild(makeRectNode(x + sz - 2.0f * sc, y + by0, 2.0f * sc, by1 - by0, t.trim), 5);
                break;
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

        m_colorToggleLbl->setString(m_autoColor ? "Auto Warna: ON" : "Auto Warna: OFF");
        m_colorToggleBg->setColor(m_autoColor ? ccColor3B{46, 118, 92} : ccColor3B{52, 56, 74});

        m_shadowToggleLbl->setString(m_addShadow ? "Shadow: ON" : "Shadow: OFF");
        m_shadowToggleBg->setColor(m_addShadow ? ccColor3B{88, 62, 148} : ccColor3B{52, 56, 74});

        m_previewThemeLbl->setString(theme.fullName);
        m_previewPatternLbl->setString(kPatternFull[patIdx]);

        // Redraw live mini preview
        m_previewCanvas->removeAllChildren();
        m_previewCanvas->addChild(makeRectNode(0.f, 0.f, 120.f, 96.f, theme.bg), 0);
        m_previewCanvas->addChild(makeRectNode(0.f, 0.f, 120.f, 10.f, theme.ground2), 1);
        m_previewCanvas->addChild(makeRectNode(0.f, 10.f, 120.f, 12.f, theme.ground1), 1);
        m_previewCanvas->addChild(makeRectNode(0.f, 21.f, 120.f, 1.5f, theme.line), 2);

        // Struktur L-shape 3 blok tersambung + 1 blok melayang
        const float sz = 25.f;
        drawMiniBlock(m_previewCanvas, 14.f, 22.f, sz, true, true, false, true, true, theme);
        drawMiniBlock(m_previewCanvas, 14.f + sz, 22.f, sz, false, true, true, false, false, theme);
        drawMiniBlock(m_previewCanvas, 14.f, 22.f + sz, sz, false, true, false, false, false, theme);
        drawMiniBlock(m_previewCanvas, 80.f, 44.f, 24.f, false, false, false, false, true, theme);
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

    void onApplyDeco(CCObject*) {
        if (!m_editorUI || !m_editorUI->m_editorLayer) return;

        auto selected = m_editorUI->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Vox Auto Deco", "Seleksi dulu blok layout yang mau didekorasi di editor!", "OK")->show();
            return;
        }

        int solidCount = 0;
        std::string decoStr = buildAutoDecoString(
            selected, m_pattern, m_themeIdx, m_editorUI->m_editorLayer,
            m_autoColor, m_addShadow, solidCount
        );

        if (!decoStr.empty()) {
            m_editorUI->deselectAll();
            m_editorUI->pasteObjects(decoStr, false, false);
            Notification::create(
                fmt::format("{} blok • {} ({})", solidCount, kPatternShort[static_cast<int>(m_pattern)], kThemes[m_themeIdx].shortName),
                NotificationIcon::Success
            )->show();
        } else if (m_autoColor) {
            Notification::create("Palet BG & Ground diupdate!", NotificationIcon::Info)->show();
        } else {
            FLAlertLayer::create("Vox Auto Deco", "Yang dipilih bukan blok solid (spike/portal dilewati).", "OK")->show();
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
