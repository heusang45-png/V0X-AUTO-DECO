#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <unordered_set>
#include <vector>

using namespace geode::prelude;

enum class DecoStyle {
    Polos = 0,
    ThreeD,
    Coral,
    Reef,
    Anathema,
    Blackhole,
    Fish,
    MultiNeon
};

enum class TabId {
    Deco = 0,
    ObjectLimit,
    Color,
    Settings
};

enum class LangId {
    ID = 0,
    EN,
    RU
};

struct ThemePreset30 {
    int id;
    const char* name;
    ccColor3B primary;
    ccColor3B secondary;
    ccColor3B accent;
    int patternMode;
};

struct ColorPalette {
    const char* name;
    ccColor3B c1;
    ccColor3B c2;
    ccColor3B c3;
    ccColor3B c4;
    ccColor3B bgTint;
};

struct VoxConfig {
    TabId activeTab = TabId::Deco;
    DecoStyle style = DecoStyle::MultiNeon;
    LangId lang = LangId::ID;

    int theme30Index = 6; // 7. Circuit
    int objectLimit = 2200;
    int baseLayer = 16;
    float glowBoost = 1.95f;
    float detailScale = 1.0f;

    bool continuousBlend = true;
    bool accuratePreview = true;
    bool multiTone = true;
    bool hideBase = false;
    bool addRotate = true;
    bool addPulse = true;
    bool autoMatchBG = true;

    bool enableFish = true;
    bool enableBlackhole = true;

    bool tBlk = true;
    bool t3D  = true;
    bool tFX  = true;

    int paletteIdx = 0;
    ccColor3B c1 = {255, 62, 165};
    ccColor3B c2 = {138, 72, 255};
    ccColor3B c3 = {35, 232, 255};
    ccColor3B c4 = {255, 214, 58};
};

namespace VoxData {
    inline const std::vector<ThemePreset30>& themes30() {
        static const std::vector<ThemePreset30> t = {
            {1,  "Amethyst",  {178, 92, 255},  {110, 42, 195},  {245, 195, 255}, 0},
            {2,  "Cosmic",    {120, 150, 255}, {58, 45, 145},   {220, 245, 255}, 0},
            {3,  "Lava",      {255, 95, 35},   {140, 35, 12},   {255, 210, 80},  1},
            {4,  "Ice",       {70, 215, 255},  {28, 95, 175},   {225, 250, 255}, 0},
            {5,  "Jungle",    {55, 225, 95},   {18, 95, 42},    {185, 255, 120}, 1},
            {6,  "Temple",    {240, 185, 55},  {125, 82, 20},   {255, 235, 130}, 5},
            {7,  "Circuit",   {32, 245, 155},  {16, 75, 145},   {120, 255, 220}, 2},
            {8,  "Castle",    {165, 185, 225}, {65, 78, 110},   {235, 245, 255}, 5},
            {9,  "Candy",     {255, 75, 185},  {175, 38, 135},  {255, 205, 240}, 3},
            {10, "Ocean",     {45, 165, 255},  {16, 58, 135},   {150, 240, 255}, 1},
            {11, "Industri",  {245, 195, 45},  {110, 85, 24},   {255, 230, 120}, 3},
            {12, "Sakura",    {255, 120, 210}, {135, 48, 118},  {255, 225, 245}, 0},
            {13, "Desert",    {235, 145, 65},  {115, 64, 24},   {255, 215, 140}, 5},
            {14, "Toxic",     {125, 255, 55},  {38, 115, 22},   {215, 255, 130}, 2},
            {15, "Storm",     {210, 130, 65},  {78, 48, 26},    {140, 210, 255}, 4},
            {16, "Void",      {145, 110, 255}, {45, 24, 98},    {220, 195, 255}, 4},
            {17, "Neon",      {255, 65, 205},  {75, 215, 255},  {255, 150, 235}, 3},
            {18, "Snow",      {170, 235, 255}, {58, 125, 185},  {245, 252, 255}, 1},
            {19, "Blood",     {235, 42, 62},   {95, 12, 20},    {255, 120, 135}, 3},
            {20, "Forest",    {135, 215, 65},  {48, 86, 22},    {210, 250, 140}, 2},
            {21, "Gothic",    {245, 65, 125},  {92, 18, 52},    {255, 185, 215}, 5},
            {22, "Matrix",    {45, 255, 115},  {14, 72, 36},    {165, 255, 195}, 2},
            {23, "Sunset",    {255, 135, 65},  {145, 38, 92},   {255, 215, 115}, 5},
            {24, "Crypt",     {155, 225, 145}, {48, 72, 56},    {225, 255, 215}, 5},
            {25, "Cloudy",    {110, 205, 255}, {36, 105, 175},  {235, 248, 255}, 1},
            {26, "Honey",     {245, 175, 55},  {112, 68, 18},   {255, 230, 140}, 0},
            {27, "Retro",     {215, 115, 255}, {88, 38, 135},   {255, 175, 245}, 0},
            {28, "Marble",    {215, 222, 238}, {82, 88, 108},   {255, 255, 255}, 4},
            {29, "Thunder",   {255, 220, 65},  {65, 95, 195},   {175, 235, 255}, 3},
            {30, "Royal",     {255, 200, 72},  {115, 76, 22},   {255, 240, 175}, 5},
        };
        return t;
    }

    inline const std::vector<ColorPalette>& palettes() {
        static const std::vector<ColorPalette> list = {
            {"MultiNeon",  {255, 62, 165},  {138, 72, 255},  {35, 232, 255},  {255, 214, 58},  {18, 10, 30}},
            {"Void",       {168, 85, 247},  {88, 28, 135},   {56, 189, 248},  {244, 114, 182}, {12, 8, 22}},
            {"R.Pink",     {255, 56, 138},  {185, 32, 96},   {255, 150, 195}, {120, 70, 255},  {26, 8, 20}},
            {"Reef",       {20, 245, 195},  {14, 145, 215},  {140, 255, 120}, {30, 90, 140},   {6, 24, 30}},
            {"Anathema",   {255, 42, 88},   {120, 14, 36},   {255, 165, 60},  {65, 12, 28},    {20, 5, 10}},
            {"Sunset",     {255, 115, 55},  {210, 45, 135},  {255, 215, 90},  {85, 35, 120},   {24, 10, 22}},
            {"Obsidian",   {215, 225, 255}, {110, 125, 165}, {70, 210, 255},  {255, 90, 180},  {12, 13, 18}},
        };
        return list;
    }

    inline ccColor3B lerpColor(ccColor3B a, ccColor3B b, float t) {
        t = std::clamp(t, 0.f, 1.f);
        return {
            static_cast<GLubyte>(a.r + (b.r - a.r) * t),
            static_cast<GLubyte>(a.g + (b.g - a.g) * t),
            static_cast<GLubyte>(a.b + (b.b - a.b) * t)
        };
    }

    inline ccColor3B sampleTone(const VoxConfig& cfg, float progress, int step) {
        const auto& th = themes30()[cfg.theme30Index % themes30().size()];
        if (!cfg.multiTone && cfg.style != DecoStyle::MultiNeon) {
            return (step % 2 == 0) ? th.primary : th.secondary;
        }
        float phase = std::fmod(progress * 3.0f + step * 0.17f, 4.0f);
        if (phase < 0.f) phase += 4.0f;
        if (phase < 1.f) return lerpColor(cfg.c1, cfg.c2, phase);
        if (phase < 2.f) return lerpColor(cfg.c2, cfg.c3, phase - 1.f);
        if (phase < 3.f) return lerpColor(cfg.c3, cfg.c4, phase - 2.f);
        return lerpColor(cfg.c4, cfg.c1, phase - 3.f);
    }

    inline const char* styleName(DecoStyle s) {
        switch (s) {
            case DecoStyle::Polos:     return "POLOS";
            case DecoStyle::ThreeD:    return "3D";
            case DecoStyle::Coral:     return "CORAL";
            case DecoStyle::Reef:      return "REEF";
            case DecoStyle::Anathema:  return "ANATHEMA";
            case DecoStyle::Blackhole: return "B.HOLE";
            case DecoStyle::Fish:      return "FISH";
            case DecoStyle::MultiNeon: return "MULTI-NEON";
        }
        return "MULTI-NEON";
    }

    inline const char* tabName(TabId t, LangId l) {
        if (l == LangId::RU) {
            switch (t) {
                case TabId::Deco:        return "DECO";
                case TabId::ObjectLimit: return "ЛИМИТ";
                case TabId::Color:       return "ЦВЕТ";
                case TabId::Settings:    return "НАСТР.";
            }
        }
        if (l == LangId::EN) {
            switch (t) {
                case TabId::Deco:        return "Deco";
                case TabId::ObjectLimit: return "Object Limit";
                case TabId::Color:       return "Color";
                case TabId::Settings:    return "Settings";
            }
        }
        switch (t) {
            case TabId::Deco:        return "Deco";
            case TabId::ObjectLimit: return "Object Limit";
            case TabId::Color:       return "Color";
            case TabId::Settings:    return "Settings";
        }
        return "Deco";
    }
}

namespace VoxEngine {
    struct Cell {
        int gx, gy;
        bool operator==(const Cell& o) const { return gx == o.gx && gy == o.gy; }
    };

    struct CellHash {
        std::size_t operator()(const Cell& c) const noexcept {
            return (static_cast<std::size_t>(c.gx) * 73856093u) ^
                   (static_cast<std::size_t>(c.gy) * 19349663u);
        }
    };

    inline Cell toCell(CCPoint p, float grid = 30.f) {
        return {
            static_cast<int>(std::floor((p.x + grid * 0.5f) / grid)),
            static_cast<int>(std::floor((p.y + grid * 0.5f) / grid))
        };
    }

    inline void applyVisual(GameObject* obj, ccColor3B col, float glowMul, int z) {
        if (!obj) return;
        obj->setColor(col);
        obj->setZOrder(z);
        if (auto* spr = typeinfo_cast<CCSprite*>(obj)) {
            spr->setColor(col);
        }
        float mul = std::clamp(0.85f + (glowMul - 1.0f) * 0.25f, 0.75f, 1.85f);
        obj->setScaleX(obj->getScaleX() * mul);
        obj->setScaleY(obj->getScaleY() * mul);
    }

    inline GameObject* place(LevelEditorLayer* lel, int id, CCPoint pos, float sx, float sy, float rot = 0.f) {
        if (!lel) return nullptr;
        auto* o = lel->createObject(id, pos, false);
        if (!o) return nullptr;
        o->setScaleX(sx);
        o->setScaleY(sy);
        o->setRotation(rot);
        return o;
    }

    inline void spawnBlackhole(LevelEditorLayer* lel, CCPoint center, const VoxConfig& cfg, int& count) {
        const int rings = 14;
        const float rx = 62.f, ry = 24.f;
        for (int i = 0; i < rings && count < cfg.objectLimit; ++i) {
            float ang = (static_cast<float>(i) / rings) * 6.2831853f;
            CCPoint p = {center.x + std::cos(ang) * rx, center.y + std::sin(ang) * ry};
            auto* seg = place(lel, 1753, p, 1.25f * cfg.glowBoost, 0.55f * cfg.glowBoost, -ang * 57.2958f);
            applyVisual(seg, VoxData::sampleTone(cfg, static_cast<float>(i) / rings, i), cfg.glowBoost, 16);
            count++;
        }
        if (count < cfg.objectLimit) {
            auto* core = place(lel, 1755, center, 2.0f, 2.0f, 0.f);
            applyVisual(core, {14, 9, 22}, 1.0f, 18);
            count++;
        }
        if (cfg.addRotate && count < cfg.objectLimit) {
            place(lel, 1346, {center.x - 90.f, center.y + 60.f}, 0.8f, 0.8f, 0.f);
            count++;
        }
    }

    inline void spawnFishGroup(LevelEditorLayer* lel, CCPoint anchor, const VoxConfig& cfg, int& count) {
        const int n = 6;
        for (int i = 0; i < n && count < cfg.objectLimit; ++i) {
            float ox = (i - 2.5f) * 38.f;
            float oy = std::sin(i * 1.05f) * 28.f + 58.f;
            auto* fish = place(lel, 1754, {anchor.x + ox, anchor.y + oy}, 0.95f, 0.72f, std::cos(i * 1.1f) * 15.f);
            applyVisual(fish, VoxData::sampleTone(cfg, i * 0.16f, i + 3), cfg.glowBoost, 15);
            count++;
        }
    }

    inline void apply(EditorUI* ui, const VoxConfig& cfg) {
        if (!ui) return;
        auto* lel = ui->m_editorLayer ? ui->m_editorLayer : LevelEditorLayer::get();
        if (!lel) return;

        auto* sel = ui->getSelectedObjects();
        if (!sel || sel->count() == 0) return;

        const auto& theme = VoxData::themes30()[cfg.theme30Index % VoxData::themes30().size()];
        const float grid = 30.f;
        std::vector<GameObject*> objs;
        std::unordered_set<Cell, CellHash> map;
        objs.reserve(sel->count());

        for (auto* o : CCArrayExt<GameObject*>(sel)) {
            if (!o) continue;
            objs.push_back(o);
            map.insert(toCell(o->getPosition(), grid));
        }

        std::sort(objs.begin(), objs.end(), [](GameObject* a, GameObject* b) {
            auto pa = a->getPosition(), pb = b->getPosition();
            return std::abs(pa.x - pb.x) > 1.f ? pa.x < pb.x : pa.y < pb.y;
        });

        float minX = objs.front()->getPosition().x;
        float maxX = objs.back()->getPosition().x;
        float span = std::max(1.f, maxX - minX);

        int count = 0, idx = 0;

        for (auto* o : objs) {
            if (count >= cfg.objectLimit) break;
            CCPoint pos = o->getPosition();
            Cell c = toCell(pos, grid);
            float t = (pos.x - minX) / span;
            ccColor3B col = VoxData::sampleTone(cfg, t, idx);

            bool right = cfg.continuousBlend && map.count({c.gx + 1, c.gy}) > 0;
            bool left  = cfg.continuousBlend && map.count({c.gx - 1, c.gy}) > 0;
            bool top   = cfg.continuousBlend && map.count({c.gx, c.gy + 1}) > 0;
            bool bot   = cfg.continuousBlend && map.count({c.gx, c.gy - 1}) > 0;

            if (cfg.tBlk && count < cfg.objectLimit) {
                int glowId = (cfg.style == DecoStyle::Anathema) ? 1888 : 1753;
                float gx = pos.x + (right ? grid * 0.5f : 0.f);
                float sx = (right ? 2.0f : (left ? 1.15f : 1.35f)) * cfg.glowBoost;
                float sy = (top && bot ? 1.1f : 1.55f) * cfg.glowBoost;
                auto* glow = place(lel, glowId, {gx, pos.y}, sx, sy, 0.f);
                applyVisual(glow, col, cfg.glowBoost, 8);
                count++;
            }

            if (cfg.tFX && !top && count < cfg.objectLimit) {
                float rot = 0.f;
                int patObj = 1752;
                switch (theme.patternMode) {
                    case 0: rot = (idx % 2 ? 45.f : -45.f); patObj = 1753; break;
                    case 1: rot = std::sin(idx * 0.9f) * 24.f; patObj = 1752; break;
                    case 2: rot = (idx % 2 ? 0.f : 90.f); patObj = 1752; break;
                    case 3: rot = -28.f; patObj = 1752; break;
                    case 4: rot = 45.f; patObj = 1888; break;
                    case 5: default: rot = 0.f; patObj = 1752; break;
                }
                auto* pObj = place(lel, patObj, {pos.x + (right ? grid * 0.5f : 0.f), pos.y + grid * 0.42f},
                                   right ? 1.75f : 0.85f, 0.42f * cfg.detailScale, rot);
                applyVisual(pObj, (idx % 2 == 0) ? theme.primary : theme.accent, cfg.glowBoost, 12);
                count++;
            }

            if (cfg.style == DecoStyle::ThreeD && cfg.t3D && count < cfg.objectLimit) {
                auto* d3 = place(lel, 1752, {pos.x + (right ? 0.f : 10.f), pos.y - 10.f}, 0.95f, 0.95f, 0.f);
                applyVisual(d3, cfg.c2, cfg.glowBoost * 0.8f, 6);
                count++;
            } else if (cfg.style == DecoStyle::Coral && cfg.tFX && !top && count < cfg.objectLimit) {
                auto* cr = place(lel, 1752, {pos.x, pos.y + grid * 0.65f}, 0.9f * cfg.detailScale, 0.9f, (idx % 2 ? 14.f : -14.f));
                applyVisual(cr, cfg.c1, cfg.glowBoost, 12);
                count++;
            } else if (cfg.style == DecoStyle::Reef && cfg.tFX && !top && count < cfg.objectLimit) {
                auto* rf = place(lel, 1753, {pos.x + (right ? grid * 0.5f : 0.f), pos.y + grid * 0.45f}, right ? 1.9f : 1.1f, 0.65f, 0.f);
                applyVisual(rf, cfg.c3, cfg.glowBoost, 11);
                count++;
            } else if (cfg.style == DecoStyle::Anathema && cfg.tFX && count < cfg.objectLimit) {
                auto* an = place(lel, 1888, {pos.x, pos.y}, 1.5f * cfg.glowBoost, 1.5f * cfg.glowBoost, 45.f * (idx % 2));
                applyVisual(an, {255, 42, 88}, cfg.glowBoost, 9);
                count++;
            }

            if (cfg.enableBlackhole && cfg.style == DecoStyle::Blackhole && idx == static_cast<int>(objs.size() / 2)) {
                spawnBlackhole(lel, {pos.x, pos.y + grid * 4.0f}, cfg, count);
            }
            if (cfg.enableFish && (cfg.style == DecoStyle::Fish || cfg.style == DecoStyle::Reef) && (idx % 9 == 0)) {
                spawnFishGroup(lel, {pos.x, pos.y + grid * 2.5f}, cfg, count);
            }

            if (cfg.hideBase) o->setVisible(false);
            idx++;
        }

        if (cfg.addPulse && count < cfg.objectLimit) {
            place(lel, 1006, {minX - 60.f, objs.front()->getPosition().y + 60.f}, 0.85f, 0.85f, 0.f);
            count++;
        }

        ui->updateButtons();
    }
}

class VoxOverlayUI : public CCLayerColor {
    VoxConfig* m_cfg = nullptr;
    EditorUI* m_editor = nullptr;

    std::vector<CCNode*> m_pages;
    std::vector<CCMenuItemSpriteExtra*> m_tabs;
    std::vector<CCMenuItemSpriteExtra*> m_styleBtns;
    std::vector<CCMenuItemSpriteExtra*> m_theme30Btns;
    std::vector<std::function<void(int)>> m_actions;

    CCDrawNode* m_panel = nullptr;
    CCDrawNode* m_preview = nullptr;
    CCLabelBMFont* m_badge = nullptr;
    CCLabelBMFont* m_limitTxt = nullptr;
    CCLabelBMFont* m_settingsTxt = nullptr;
    CCSize m_boxSize = {590.f, 345.f};

    void drawBox(CCDrawNode* dn, CCPoint a, CCPoint b, ccColor4F fill, float borderW, ccColor4F border) {
        CCPoint pts[4] = {{a.x, a.y}, {b.x, a.y}, {b.x, b.y}, {a.x, b.y}};
        dn->drawPolygon(pts, 4, fill, borderW, border);
    }

    template <typename Fn>
    CCMenuItemSpriteExtra* makeBtn(CCNode* spr, Fn&& fn, int tag = 0) {
        auto* btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(VoxOverlayUI::onAction));
        btn->setTag(tag);
        int idx = static_cast<int>(m_actions.size());
        m_actions.push_back(std::forward<Fn>(fn));
        btn->setZOrder(idx);
        return btn;
    }

    void onAction(CCObject* sender) {
        auto* item = typeinfo_cast<CCMenuItemSpriteExtra*>(sender);
        if (!item) return;
        int idx = item->getZOrder();
        if (idx >= 0 && idx < static_cast<int>(m_actions.size())) {
            m_actions[idx](item->getTag());
        }
    }

public:
    static VoxOverlayUI* create(EditorUI* editor, VoxConfig& cfg) {
        auto* ret = new VoxOverlayUI();
        if (ret && ret->initWithColor({0, 0, 0, 155})) {
            ret->m_editor = editor;
            ret->m_cfg = &cfg;
            ret->buildUI();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    void buildUI() {
        auto win = CCDirector::sharedDirector()->getWinSize();
        setContentSize(win);
        setTouchEnabled(true);

        auto* root = CCNode::create();
        root->setPosition({(win.width - m_boxSize.width) * 0.5f, (win.height - m_boxSize.height) * 0.5f});
        addChild(root, 1);

        m_panel = CCDrawNode::create();
        root->addChild(m_panel, -1);

        auto* title = CCLabelBMFont::create("VOX AUTO DECO v10.0", "bigFont.fnt");
        title->setScale(0.56f);
        title->setPosition({m_boxSize.width * 0.5f, m_boxSize.height - 22.f});
        root->addChild(title, 5);

        auto* tabMenu = CCMenu::create();
        tabMenu->setPosition({0.f, 0.f});
        for (int i = 0; i < 4; ++i) {
            auto* lbl = CCLabelBMFont::create(VoxData::tabName(static_cast<TabId>(i), m_cfg->lang), "bigFont.fnt");
            lbl->setScale(0.40f);
            auto* btn = makeBtn(lbl, [this](int t) {
                m_cfg->activeTab = static_cast<TabId>(t);
                refresh();
            }, i);
            btn->setPosition({m_boxSize.width * (0.14f + i * 0.20f), m_boxSize.height - 54.f});
            tabMenu->addChild(btn);
            m_tabs.push_back(btn);

            auto* page = CCNode::create();
            page->setVisible(i == static_cast<int>(m_cfg->activeTab));
            root->addChild(page, 2);
            m_pages.push_back(page);
        }

        auto* langBtn = makeBtn(CCLabelBMFont::create("LANG", "chatFont.fnt"), [this](int) {
            m_cfg->lang = static_cast<LangId>((static_cast<int>(m_cfg->lang) + 1) % 3);
            for (size_t i = 0; i < m_tabs.size(); ++i) {
                if (auto* lbl = typeinfo_cast<CCLabelBMFont*>(m_tabs[i]->getNormalImage())) {
                    lbl->setString(VoxData::tabName(static_cast<TabId>(i), m_cfg->lang));
                }
            }
            refresh();
        });
        langBtn->setPosition({m_boxSize.width - 74.f, m_boxSize.height - 54.f});
        tabMenu->addChild(langBtn);

        auto* closeLbl = CCLabelBMFont::create("X", "bigFont.fnt");
        closeLbl->setColor({255, 95, 130});
        closeLbl->setScale(0.55f);
        auto* closeBtn = makeBtn(closeLbl, [this](int) {
            removeFromParentAndCleanup(true);
        });
        closeBtn->setPosition({m_boxSize.width - 26.f, m_boxSize.height - 22.f});
        tabMenu->addChild(closeBtn);
        root->addChild(tabMenu, 8);

        // TAB 0: 8 Style + 30 Themes + Chips
        auto* styleMenu = CCMenu::create();
        styleMenu->setPosition({m_boxSize.width * 0.5f, m_boxSize.height * 0.71f});
        for (int i = 0; i < 8; ++i) {
            auto* lbl = CCLabelBMFont::create(VoxData::styleName(static_cast<DecoStyle>(i)), "bigFont.fnt");
            lbl->setScale(0.33f);
            auto* btn = makeBtn(lbl, [this](int s) {
                m_cfg->style = static_cast<DecoStyle>(s);
                refresh();
            }, i);
            btn->setPosition({((i % 4) - 1.5f) * 126.f, (i < 4 ? 12.f : -12.f)});
            styleMenu->addChild(btn);
            m_styleBtns.push_back(btn);
        }
        m_pages[0]->addChild(styleMenu);

        auto* t30Menu = CCMenu::create();
        t30Menu->setPosition({m_boxSize.width * 0.5f, m_boxSize.height * 0.51f});
        const auto& t30 = VoxData::themes30();
        for (size_t i = 0; i < t30.size(); ++i) {
            std::string txt = fmt::format("{}.{}", t30[i].id, t30[i].name);
            auto* l = CCLabelBMFont::create(txt.c_str(), "chatFont.fnt");
            l->setScale(0.46f);
            auto* b = makeBtn(l, [this](int idx) {
                m_cfg->theme30Index = idx % static_cast<int>(VoxData::themes30().size());
                refresh();
            }, static_cast<int>(i));
            int col = static_cast<int>(i) % 6;
            int row = static_cast<int>(i) / 6;
            b->setPosition({(col - 2.5f) * 92.f, (2.f - row) * 16.f});
            t30Menu->addChild(b);
            m_theme30Btns.push_back(b);
        }
        m_pages[0]->addChild(t30Menu);

        auto* chipMenu = CCMenu::create();
        chipMenu->setPosition({m_boxSize.width * 0.5f, m_boxSize.height * 0.355f});
        const char* chips[8] = {"BLK", "3D", "FX", "FISH", "B.HOLE", "HIDE", "ROT", "PULSE"};
        for (int i = 0; i < 8; ++i) {
            auto* l = CCLabelBMFont::create(chips[i], "chatFont.fnt");
            l->setScale(0.66f);
            auto* b = makeBtn(l, [this](int t) {
                switch (t) {
                    case 0: m_cfg->tBlk = !m_cfg->tBlk; break;
                    case 1: m_cfg->t3D = !m_cfg->t3D; break;
                    case 2: m_cfg->tFX = !m_cfg->tFX; break;
                    case 3: m_cfg->enableFish = !m_cfg->enableFish; break;
                    case 4: m_cfg->enableBlackhole = !m_cfg->enableBlackhole; break;
                    case 5: m_cfg->hideBase = !m_cfg->hideBase; break;
                    case 6: m_cfg->addRotate = !m_cfg->addRotate; break;
                    case 7: m_cfg->addPulse = !m_cfg->addPulse; break;
                }
                refresh();
            }, i);
            b->setPosition({(i - 3.5f) * 66.f, 0.f});
            chipMenu->addChild(b);
        }
        m_pages[0]->addChild(chipMenu);

        // TAB 1: OBJECT LIMIT
        m_limitTxt = CCLabelBMFont::create("", "bigFont.fnt");
        m_limitTxt->setScale(0.54f);
        m_limitTxt->setPosition({m_boxSize.width * 0.5f, m_boxSize.height * 0.66f});
        m_pages[1]->addChild(m_limitTxt);

        auto* limMenu = CCMenu::create();
        limMenu->setPosition({m_boxSize.width * 0.5f, m_boxSize.height * 0.52f});
        const int steps[4] = {-500, -100, 100, 500};
        const char* sLbl[4] = {"-500", "-100", "+100", "+500"};
        for (int i = 0; i < 4; ++i) {
            auto* l = CCLabelBMFont::create(sLbl[i], "bigFont.fnt");
            l->setScale(0.45f);
            auto* b = makeBtn(l, [this](int d) {
                m_cfg->objectLimit = std::clamp(m_cfg->objectLimit + d, 100, 20000);
                refresh();
            }, steps[i]);
            b->setPosition({(i - 1.5f) * 90.f, 0.f});
            limMenu->addChild(b);
        }
        m_pages[1]->addChild(limMenu);

        // TAB 2: COLOR
        auto* colMenu = CCMenu::create();
        colMenu->setPosition({m_boxSize.width * 0.5f, m_boxSize.height * 0.58f});
        const auto& pals = VoxData::palettes();
        for (size_t i = 0; i < pals.size(); ++i) {
            auto* l = CCLabelBMFont::create(pals[i].name, "chatFont.fnt");
            l->setScale(0.82f);
            auto* b = makeBtn(l, [this](int idx) {
                const auto& ps = VoxData::palettes();
                m_cfg->paletteIdx = idx % static_cast<int>(ps.size());
                const auto& p = ps[m_cfg->paletteIdx];
                m_cfg->c1 = p.c1; m_cfg->c2 = p.c2; m_cfg->c3 = p.c3; m_cfg->c4 = p.c4;
                refresh();
            }, static_cast<int>(i));
            int col = static_cast<int>(i) % 4;
            int row = static_cast<int>(i) / 4;
            b->setPosition({(col - 1.5f) * 116.f, (0.5f - row) * 34.f});
            colMenu->addChild(b);
        }
        m_pages[2]->addChild(colMenu);

        // TAB 3: SETTINGS
        m_settingsTxt = CCLabelBMFont::create("", "chatFont.fnt");
        m_settingsTxt->setScale(0.82f);
        m_settingsTxt->setPosition({m_boxSize.width * 0.5f, m_boxSize.height * 0.68f});
        m_pages[3]->addChild(m_settingsTxt);

        auto* setMenu = CCMenu::create();
        setMenu->setPosition({m_boxSize.width * 0.5f, m_boxSize.height * 0.53f});
        auto addSet = [&](const char* txt, float x, float y, std::function<void()> fn) {
            auto* l = CCLabelBMFont::create(txt, "chatFont.fnt");
            l->setScale(0.80f);
            auto* b = makeBtn(l, [this, fn](int) { fn(); refresh(); });
            b->setPosition({x, y});
            setMenu->addChild(b);
        };
        addSet("[BLEND: ON/OFF]", -145.f,  16.f, [this]{ m_cfg->continuousBlend = !m_cfg->continuousBlend; });
        addSet("[GLOW +0.25]",       0.f,  16.f, [this]{ m_cfg->glowBoost = (m_cfg->glowBoost >= 2.75f) ? 1.0f : m_cfg->glowBoost + 0.25f; });
        addSet("[FISH ON/OFF]",    145.f,  16.f, [this]{ m_cfg->enableFish = !m_cfg->enableFish; });
        addSet("[MULTI-TONE]",    -145.f, -18.f, [this]{ m_cfg->multiTone = !m_cfg->multiTone; });
        addSet("[HIDE BASE]",         0.f, -18.f, [this]{ m_cfg->hideBase = !m_cfg->hideBase; });
        addSet("[B.HOLE ON/OFF]",  145.f, -18.f, [this]{ m_cfg->enableBlackhole = !m_cfg->enableBlackhole; });
        m_pages[3]->addChild(setMenu);

        // Preview
        m_preview = CCDrawNode::create();
        m_preview->setPosition({m_boxSize.width * 0.08f, m_boxSize.height * 0.16f});
        root->addChild(m_preview, 4);

        m_badge = CCLabelBMFont::create("", "chatFont.fnt");
        m_badge->setScale(0.68f);
        m_badge->setPosition({m_boxSize.width * 0.34f, m_boxSize.height * 0.09f});
        root->addChild(m_badge, 5);

        auto* runMenu = CCMenu::create();
        runMenu->setPosition({m_boxSize.width * 0.83f, m_boxSize.height * 0.21f});
        auto* runLbl = CCLabelBMFont::create("DECORATE!", "bigFont.fnt");
        runLbl->setScale(0.62f);
        auto* runBtn = makeBtn(runLbl, [this](int) {
            if (m_editor && m_cfg) VoxEngine::apply(m_editor, *m_cfg);
            removeFromParentAndCleanup(true);
        });
        runMenu->addChild(runBtn);
        root->addChild(runMenu, 7);

        refresh();
    }

    void refresh() {
        if (!m_cfg) return;
        auto& cfg = *m_cfg;
        const auto& pal = VoxData::palettes()[cfg.paletteIdx % VoxData::palettes().size()];
        const auto& th = VoxData::themes30()[cfg.theme30Index % VoxData::themes30().size()];

        if (m_panel) {
            m_panel->clear();
            drawBox(m_panel, {0.f, 0.f}, {m_boxSize.width, m_boxSize.height},
                    {pal.bgTint.r / 255.f, pal.bgTint.g / 255.f, pal.bgTint.b / 255.f, 0.97f},
                    2.2f, {cfg.c1.r / 255.f, cfg.c1.g / 255.f, cfg.c1.b / 255.f, 0.95f});
            drawBox(m_panel, {m_boxSize.width * 0.06f, m_boxSize.height * 0.12f}, {m_boxSize.width * 0.64f, m_boxSize.height * 0.31f},
                    {0.03f, 0.02f, 0.06f, 0.92f}, 1.4f, {cfg.c3.r / 255.f, cfg.c3.g / 255.f, cfg.c3.b / 255.f, 0.75f});
        }

        for (size_t i = 0; i < m_pages.size(); ++i) m_pages[i]->setVisible(static_cast<int>(i) == static_cast<int>(cfg.activeTab));
        for (size_t i = 0; i < m_tabs.size(); ++i) {
            bool active = (static_cast<int>(i) == static_cast<int>(cfg.activeTab));
            m_tabs[i]->setColor(active ? cfg.c1 : ccColor3B{150, 150, 185});
            m_tabs[i]->setScale(active ? 1.08f : 0.94f);
        }
        for (size_t i = 0; i < m_styleBtns.size(); ++i) {
            m_styleBtns[i]->setColor(static_cast<int>(i) == static_cast<int>(cfg.style) ? cfg.c3 : ccColor3B{190, 190, 215});
        }
        for (size_t i = 0; i < m_theme30Btns.size(); ++i) {
            m_theme30Btns[i]->setColor(static_cast<int>(i) == cfg.theme30Index ? VoxData::themes30()[i].accent : ccColor3B{175, 175, 200});
        }

        if (m_limitTxt) m_limitTxt->setString(fmt::format("OBJECT LIMIT: {}", cfg.objectLimit).c_str());
        if (m_settingsTxt) {
            m_settingsTxt->setString(fmt::format(
                "Glow {:.2f}x | Blend {} | Fish {} | B.Hole {}",
                cfg.glowBoost, cfg.continuousBlend ? "ON" : "OFF",
                cfg.enableFish ? "ON" : "OFF", cfg.enableBlackhole ? "ON" : "OFF"
            ).c_str());
        }
        if (m_badge) {
            m_badge->setString(fmt::format(
                "{}.{} | {} | Fish:{} | BH:{}",
                th.id, th.name, VoxData::styleName(cfg.style),
                cfg.enableFish ? "ON" : "OFF", cfg.enableBlackhole ? "ON" : "OFF"
            ).c_str());
        }

        if (m_preview) {
            m_preview->clear();
            const int n = 9;
            const float cellW = cfg.continuousBlend ? 29.f : 23.f;
            const float gap = cfg.continuousBlend ? 0.f : 6.f;
            const float h = 24.f;

            float gAlpha = std::clamp(0.16f * cfg.glowBoost, 0.1f, 0.5f);
            drawBox(m_preview, {-6.f, -6.f}, {n * (cellW + gap) + 6.f, h + 6.f},
                    {cfg.c2.r / 255.f, cfg.c2.g / 255.f, cfg.c2.b / 255.f, gAlpha}, 0.f, {0, 0, 0, 0});

            for (int i = 0; i < n; ++i) {
                float x = i * (cellW + gap);
                ccColor3B col = VoxData::sampleTone(cfg, static_cast<float>(i) / n, i);
                ccColor4F fill{col.r / 255.f, col.g / 255.f, col.b / 255.f, cfg.hideBase ? 0.14f : 0.42f};
                ccColor4F edge{col.r / 255.f, col.g / 255.f, col.b / 255.f, 0.98f};
                drawBox(m_preview, {x, 0.f}, {x + cellW, h}, fill, 2.2f, edge);
                m_preview->drawSegment({x + 3.f, h * 0.35f}, {x + cellW - 3.f, h * 0.78f}, 1.5f,
                                       {th.accent.r / 255.f, th.accent.g / 255.f, th.accent.b / 255.f, 0.92f});
            }
            if (cfg.enableBlackhole && cfg.style == DecoStyle::Blackhole) {
                m_preview->drawCircle({n * (cellW + gap) * 0.5f, h + 13.f}, 10.f, {0.04f, 0.02f, 0.08f, 1.f}, 2.f, {1.f, 0.35f, 0.7f, 1.f}, 24);
            }
            if (cfg.enableFish && (cfg.style == DecoStyle::Fish || cfg.style == DecoStyle::Reef)) {
                for (int i = 0; i < 3; ++i) {
                    m_preview->drawDot({35.f + i * 55.f, h + 12.f + (i % 2 ? 3.f : -2.f)}, 4.f, {0.2f, 0.95f, 1.f, 0.95f});
                }
            }
        }
    }
};

class $modify(VoxEditorUI, EditorUI) {
    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;
        auto* lbl = CCLabelBMFont::create("V", "bigFont.fnt");
        lbl->setColor({255, 95, 210});
        auto* btn = CCMenuItemSpriteExtra::create(lbl, this, menu_selector(VoxEditorUI::onVox));
        btn->setScale(0.95f);
        auto* menu = CCMenu::createWithItem(btn);
        menu->setPosition({getContentSize().width - 34.f, getContentSize().height - 96.f});
        addChild(menu, 120);
        return true;
    }

    void onVox(CCObject*) {
        static VoxConfig cfg;
        if (auto* overlay = VoxOverlayUI::create(this, cfg)) {
            addChild(overlay, 500);
        }
    }
};
