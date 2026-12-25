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
    const char* descID;
    const char* descEN;
    const char* descRU;
    int patternMode;
};

struct VoxConfig {
    DecoStyle style = DecoStyle::MultiNeon;
    LangId lang = LangId::ID;

    int themeIdx = 16;
    int layer = 6;
    int objectLimit = 2400;
    float glowBoost = 1.65f;
    float detailScale = 1.0f;

    bool is3D = false;
    bool bgOn = true;
    bool hideBlocks = false;
    bool hideSlopes = false;
    bool hideHazards = false;
    bool enableFish = true;
    bool enableBlackhole = true;
    bool continuousBlend = true;
    bool addRotate = true;
    bool addPulse = true;
    bool multiTone = true;

    bool tBlocks = true;
    bool tSlopes = true;
    bool tSpikes = true;
    bool tSaws = true;
    bool tOrbs = true;

    int detailMode = 2;
    int patternMode = 0;
    int bgStyle = 0;
};

namespace VoxLoc {
    inline const char* studioTitle(LangId l) {
        if (l == LangId::RU) return "VOX AUTO DECO СТУДИЯ";
        if (l == LangId::EN) return "VOX'S AUTO DECO STUDIO";
        return "VOX AUTO DECO STUDIO";
    }
    inline const char* allStylesTitle(LangId l) {
        if (l == LangId::RU) return "ВСЕ СТИЛИ ДЕКОРА";
        if (l == LangId::EN) return "ALL DECO STYLES";
        return "SEMUA GAYA DECO";
    }
    inline const char* settingsTitle(LangId l) {
        if (l == LangId::RU) return "НАСТРОЙКИ СТУДИИ";
        if (l == LangId::EN) return "STUDIO SETTINGS";
        return "PENGATURAN STUDIO";
    }
    inline const char* decorateBtn(LangId l) {
        if (l == LangId::RU) return "ДЕКОР!";
        if (l == LangId::EN) return "DECORATE!";
        return "TERAPKAN DECO";
    }
    inline const char* clearBtn(LangId l) {
        if (l == LangId::RU) return "ОЧИСТИТЬ";
        if (l == LangId::EN) return "CLEAR DECO";
        return "HAPUS DECO";
    }
    inline const char* settingsBtn(LangId l) {
        if (l == LangId::RU) return "НАСТР.";
        if (l == LangId::EN) return "SETTINGS";
        return "PENGATURAN";
    }
    inline const char* previewEmpty(LangId l) {
        if (l == LangId::RU) return "Выберите блоки в редакторе для предпросмотра!";
        if (l == LangId::EN) return "Select blocks in editor to preview!";
        return "Pilih blok di editor untuk melihat preview!";
    }
    inline const char* langLabel(LangId l) {
        if (l == LangId::RU) return "RU";
        if (l == LangId::EN) return "EN";
        return "ID";
    }
    inline const char* styleShort(DecoStyle s) {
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
}

namespace VoxData {
    inline const std::vector<ThemePreset30>& themes30() {
        static const std::vector<ThemePreset30> t = {
            {1,  "MODERN",    {240, 240, 250}, {85, 90, 120},   {110, 225, 255}, "Blok modern bersih & outline neon tajam", "Clean modern blocks & crisp neon outlines", "Чистые современные блоки и неон", 0},
            {2,  "TECH",      {55, 235, 195},  {24, 95, 105},   {170, 255, 235}, "Jalur sirkuit & sudut mekanis", "Circuit lines & mechanical corner trims", "Линии схем и техно-рамки", 2},
            {3,  "HELL",      {255, 58, 48},   {120, 18, 22},   {255, 185, 75},  "Glow merah membara & aksen hazard", "Blazing crimson glow & jagged hazard trims", "Огненное свечение и рамки", 1},
            {4,  "CYBER",     {255, 68, 200},  {52, 220, 255},  {255, 210, 245}, "Strip neon cyberpunk dua arah", "Cyberpunk dual-tone neon strips & grids", "Киберпанк неон и сетка", 3},
            {5,  "VOID",      {165, 95, 255},  {48, 22, 96},    {225, 195, 255}, "Inti void gelap & glow ungu metalik", "Dark void core with metallic violet glow", "Тёмная пустота и фиолетовый неон", 4},
            {6,  "ABYSSAL",   {42, 145, 255},  {16, 42, 95},    {145, 235, 255}, "Kedalaman laut dalam & sorotan tipis", "Deep abyssal glow & floating highlights", "Глубокое свечение бездны", 1},
            {7,  "GLOW",      {125, 255, 95},  {35, 130, 55},   {220, 255, 185}, "Bloom berlapis & border tegas", "Multi-layer soft bloom & sharp border", "Мягкое свечение и контур", 0},
            {8,  "CIRCUIT",   {32, 245, 155},  {16, 75, 145},   {120, 255, 220}, "Jalur sirkuit & node berdenyut", "Tech circuit paths & pulse nodes", "Схемы и пульсирующие узлы", 2},
            {9,  "MOONLIT",   {155, 185, 255}, {48, 58, 108},   {235, 242, 255}, "Rim cahaya bulan & isi gelap halus", "Cool moonlight rim & subtle dark fill", "Лунный контур и тёмный центр", 0},
            {10, "SKYLINE",   {255, 150, 95},  {98, 42, 118},   {255, 225, 150}, "Garis cakrawala & aksen vertikal", "Horizon strips & vertical accent bars", "Горизонт и вертикальные полосы", 5},
            {11, "FORTRESS",  {175, 185, 205}, {65, 72, 92},    {235, 240, 250}, "Bingkai benteng tebal & sudut kuat", "Heavy stone frames & braced corners", "Массивные рамки крепости", 5},
            {12, "FROST",     {95, 225, 255},  {32, 102, 175},  {230, 250, 255}, "Bevel es & tepi kristal", "Icy bevels & crystalline top rims", "Ледяные грани и блеск", 0},
            {13, "VOLTAGE",   {255, 225, 55},  {65, 95, 195},   {175, 240, 255}, "Bar listrik & kontras tinggi", "Electric spark bars & high-contrast glow", "Высокое напряжение и контраст", 3},
            {14, "CANDY",     {255, 95, 190},  {185, 48, 145},  {255, 215, 240}, "Blok pastel-neon berlapis", "Vibrant pastel-neon layered blocks", "Яркие неоновые слои", 3},
            {15, "NEON",      {255, 62, 165},  {138, 72, 255},  {35, 232, 255},  "Gradien multi-neon & outline tajam", "Full multi-neon gradient & razor outlines", "Мульти-неон и чёткие края", 3},
            {16, "NIGHTMARE", {235, 42, 82},   {72, 12, 32},    {255, 130, 150}, "Outline gelap & denyut merah", "Dark oppressive outline & crimson pulse", "Тёмный контур и красный пульс", 4},
            {17, "REACTOR",   {118, 255, 62},  {22, 82, 28},    {205, 255, 140}, "Batang reaktor & lantai hazard", "Toxic fuel rods & hazard-striped floors", "Реактор и полосы опасности", 2},
            {18, "GILDED",    {255, 205, 78},  {125, 84, 24},   {255, 242, 180}, "Tepi emas & inti gelap mewah", "Ornate gold rims & royal dark core", "Золотые края и тёмный центр", 5},
            {19, "STONE",     {170, 175, 185}, {72, 75, 85},    {225, 228, 235}, "Lapisan batu & border pahat", "Layered rock plates & carved borders", "Каменные плиты и грани", 5},
            {20, "SOLAR",     {255, 145, 45},  {155, 48, 18},   {255, 225, 110}, "Flare surya & inti hangat", "Radiant solar flare edges & warm core", "Солнечные края и тепло", 1},
            {21, "INFERNO",   {255, 78, 35},   {115, 22, 12},   {255, 198, 78},  "Bara api & celah menyala", "Scorched embers & bright molten seams", "Раскалённые угли и швы", 1},
            {22, "THORN",     {155, 235, 75},  {48, 92, 24},    {220, 255, 155}, "Aksen duri & tepi tajam", "Sharp vine trims & spiked edges", "Острые шипы и рамки", 2},
            {23, "WHITEOUT",  {235, 242, 255}, {120, 132, 158}, {255, 255, 255}, "Rim terang minimalis & glow lembut", "Minimalist bright rim & soft frost glow", "Светлый контур и мягкий свет", 4},
            {24, "PULSEGRID", {72, 245, 255},  {145, 65, 255},  {255, 125, 220}, "Grid tersinkron & persimpangan nyala", "Synced grid bars & glowing intersections", "Синхронная сетка и узлы", 2},
            {25, "RETROWAVE", {255, 92, 185},  {112, 48, 215},  {255, 210, 95},  "Cakrawala retro 80-an & garis grid", "80s magenta-violet horizon & grid lines", "Ретро-горизонт и сетка", 3},
            {26, "CELESTIAL", {195, 210, 255}, {78, 52, 155},   {255, 235, 195}, "Rim bintang & halo kosmik", "Starlit rims & cosmic halo accents", "Звёздные края и ореол", 0},
            {27, "CORAL",     {255, 118, 138}, {145, 38, 82},   {255, 215, 185}, "Siluet karang organik & glow hangat", "Organic reef silhouettes & warm glow", "Коралловые силуэты и свет", 1},
            {28, "REEF",      {24, 240, 200},  {16, 120, 185},  {155, 255, 180}, "Bingkai terumbu & aksen ikan", "Oceanic reef frames & swimming accents", "Рифовые рамки и акценты", 1},
            {29, "ANATHEMA",  {255, 42, 88},   {110, 14, 34},   {255, 160, 62},  "Kedalaman gelap & rim merah tua", "Heavy dark depth with crimson rim glow", "Глубокая тьма и алый контур", 4},
            {30, "BLACKHOLE", {255, 78, 148},  {88, 24, 125},   {255, 190, 225}, "Cincin akresi & outline void", "Accretion ring core & void outlines", "Кольцо аккреции и пустота", 4},
        };
        return t;
    }

    inline const char* themeDesc(const ThemePreset30& th, LangId l) {
        if (l == LangId::RU) return th.descRU;
        if (l == LangId::EN) return th.descEN;
        return th.descID;
    }

    inline ccColor3B lerpColor(ccColor3B a, ccColor3B b, float t) {
        t = std::clamp(t, 0.f, 1.f);
        return {
            static_cast<GLubyte>(a.r + (b.r - a.r) * t),
            static_cast<GLubyte>(a.g + (b.g - a.g) * t),
            static_cast<GLubyte>(a.b + (b.b - a.b) * t)
        };
    }

    inline ccColor3B sampleMultiTone(const VoxConfig& cfg, float progress, int idx) {
        const auto& th = themes30()[cfg.themeIdx % themes30().size()];
        if (!cfg.multiTone && cfg.style != DecoStyle::MultiNeon) {
            return (idx % 2 == 0) ? th.primary : th.secondary;
        }
        ccColor3B c1 = {255, 62, 165};
        ccColor3B c2 = {138, 72, 255};
        ccColor3B c3 = {35, 232, 255};
        ccColor3B c4 = th.accent;
        float phase = std::fmod(progress * 3.0f + idx * 0.17f, 4.0f);
        if (phase < 0.f) phase += 4.0f;
        if (phase < 1.f) return lerpColor(c1, c2, phase);
        if (phase < 2.f) return lerpColor(c2, c3, phase - 1.f);
        if (phase < 3.f) return lerpColor(c3, c4, phase - 2.f);
        return lerpColor(c4, c1, phase - 3.f);
    }
}

namespace VoxEngine {
    struct Cell {
        int gx, gy;
        bool operator==(const Cell& o) const { return gx == o.gx && gy == o.gy; }
    };
    struct CellHash {
        std::size_t operator()(const Cell& c) const noexcept {
            return (static_cast<std::size_t>(c.gx) * 73856093u) ^ (static_cast<std::size_t>(c.gy) * 19349663u);
        }
    };

    inline Cell toCell(CCPoint p, float grid = 30.f) {
        return {
            static_cast<int>(std::floor((p.x + grid * 0.5f) / grid)),
            static_cast<int>(std::floor((p.y + grid * 0.5f) / grid))
        };
    }

    inline GameObject* place(LevelEditorLayer* lel, int id, CCPoint pos, float sx, float sy, float rot, ccColor3B col, int z) {
        if (!lel) return nullptr;
        auto* o = lel->createObject(id, pos, false);
        if (!o) return nullptr;
        o->setScaleX(sx);
        o->setScaleY(sy);
        o->setRotation(rot);
        o->setColor(col);
        o->setZOrder(z);
        if (auto* spr = typeinfo_cast<CCSprite*>(o)) spr->setColor(col);
        return o;
    }

    inline void passOutlineAndGlow(LevelEditorLayer* lel, CCPoint p, Cell c, const std::unordered_set<Cell, CellHash>& map,
                                   const ThemePreset30& th, const VoxConfig& cfg, ccColor3B tone, int idx, int& count) {
        const float grid = 30.f;
        bool right = cfg.continuousBlend && map.count({c.gx + 1, c.gy}) > 0;
        bool left  = cfg.continuousBlend && map.count({c.gx - 1, c.gy}) > 0;
        bool top   = cfg.continuousBlend && map.count({c.gx, c.gy + 1}) > 0;
        bool bot   = cfg.continuousBlend && map.count({c.gx, c.gy - 1}) > 0;

        if (!top && count < cfg.objectLimit) {
            place(lel, 1752, {p.x + (right ? grid * 0.5f : 0.f), p.y + grid * 0.46f}, right ? 1.98f : 1.0f, 0.20f, 0.f, th.accent, cfg.layer + 6);
            count++;
        }
        if (!bot && count < cfg.objectLimit) {
            place(lel, 1752, {p.x + (right ? grid * 0.5f : 0.f), p.y - grid * 0.46f}, right ? 1.98f : 1.0f, 0.20f, 0.f, tone, cfg.layer + 5);
            count++;
        }
        if (!left && count < cfg.objectLimit) {
            place(lel, 1752, {p.x - grid * 0.46f, p.y}, 0.20f, 1.0f, 0.f, th.primary, cfg.layer + 5);
            count++;
        }
        if (!right && count < cfg.objectLimit) {
            place(lel, 1752, {p.x + grid * 0.46f, p.y}, 0.20f, 1.0f, 0.f, th.accent, cfg.layer + 5);
            count++;
        }
        if (count < cfg.objectLimit) {
            int glowId = (cfg.style == DecoStyle::Anathema) ? 1888 : 1753;
            float sx = (right ? 1.62f : (left ? 1.02f : 1.12f));
            float sy = (top && bot) ? 0.92f : 1.18f;
            place(lel, glowId, {p.x + (right ? grid * 0.5f : 0.f), p.y}, sx, sy, 0.f, tone, cfg.layer);
            count++;
        }
        if (cfg.detailMode >= 1 && !top && count < cfg.objectLimit) {
            float rot = (cfg.patternMode == 2 || th.patternMode == 2) ? ((idx % 2) ? 0.f : 90.f) : ((idx % 2) ? 35.f : -35.f);
            place(lel, 1752, {p.x, p.y + grid * 0.26f}, 0.72f * cfg.detailScale, 0.25f, rot, th.primary, cfg.layer + 4);
            count++;
        }
    }

    inline void passStyle(LevelEditorLayer* lel, CCPoint p, int idx, const ThemePreset30& th, const VoxConfig& cfg, ccColor3B tone, int& count) {
        switch (cfg.style) {
            case DecoStyle::Polos:
                break;
            case DecoStyle::ThreeD:
                if (count < cfg.objectLimit) {
                    place(lel, 1752, {p.x + 10.f, p.y - 10.f}, 0.92f, 0.92f, 0.f, th.secondary, cfg.layer - 2);
                    count++;
                }
                break;
            case DecoStyle::Coral:
                if (idx % 3 == 0 && count < cfg.objectLimit) {
                    place(lel, 1752, {p.x, p.y + 24.f}, 0.85f * cfg.detailScale, 0.88f, (idx % 2 ? 16.f : -16.f), tone, cfg.layer + 7);
                    count++;
                }
                break;
            case DecoStyle::Reef:
                if (idx % 2 == 0 && count < cfg.objectLimit) {
                    place(lel, 1753, {p.x, p.y + 18.f}, 1.2f, 0.55f, 0.f, th.accent, cfg.layer + 6);
                    count++;
                }
                break;
            case DecoStyle::Anathema:
                if (count < cfg.objectLimit) {
                    place(lel, 1888, p, 1.32f, 1.32f, 45.f * (idx % 2), {255, 42, 88}, cfg.layer + 3);
                    count++;
                }
                break;
            case DecoStyle::Blackhole:
                break;
            case DecoStyle::Fish:
                if (cfg.enableFish && idx % 7 == 0) {
                    for (int k = 0; k < 4 && count < cfg.objectLimit; ++k) {
                        place(lel, 1754, {p.x + (k - 1.5f) * 34.f, p.y + 68.f + std::sin(k * 1.2f) * 18.f}, 0.9f, 0.68f, std::cos(k) * 14.f, tone, cfg.layer + 9);
                        count++;
                    }
                }
                break;
            case DecoStyle::MultiNeon:
                if (count < cfg.objectLimit) {
                    place(lel, 1753, p, 1.05f, 1.05f, 0.f, tone, cfg.layer + 2);
                    count++;
                }
                break;
        }
    }

    inline void spawnBlackhole(LevelEditorLayer* lel, CCPoint c, const ThemePreset30& th, const VoxConfig& cfg, int& count) {
        const int segs = 16;
        for (int i = 0; i < segs && count < cfg.objectLimit; ++i) {
            float a = (static_cast<float>(i) / segs) * 6.2831853f;
            place(lel, 1753, {c.x + std::cos(a) * 68.f, c.y + std::sin(a) * 22.f}, 1.15f, 0.42f, -a * 57.2958f, th.primary, cfg.layer + 10);
            count++;
        }
        if (count < cfg.objectLimit) {
            place(lel, 1755, c, 1.9f, 1.9f, 0.f, {10, 8, 16}, cfg.layer + 12);
            count++;
        }
        if (cfg.addRotate && count < cfg.objectLimit) {
            place(lel, 1346, {c.x - 95.f, c.y + 55.f}, 0.8f, 0.8f, 0.f, th.accent, cfg.layer + 12);
            count++;
        }
    }

    inline void apply(EditorUI* ui, const VoxConfig& cfg) {
        if (!ui) return;
        auto* lel = ui->m_editorLayer ? ui->m_editorLayer : LevelEditorLayer::get();
        if (!lel) return;
        auto* sel = ui->getSelectedObjects();
        if (!sel || sel->count() == 0) return;

        const auto& th = VoxData::themes30()[cfg.themeIdx % VoxData::themes30().size()];
        const float grid = 30.f;

        std::vector<GameObject*> objs;
        std::unordered_set<Cell, CellHash> map;
        objs.reserve(sel->count());
        for (auto* o : CCArrayExt<GameObject*>(sel)) {
            if (!o) continue;
            objs.push_back(o);
            map.insert(toCell(o->getPosition(), grid));
        }
        if (objs.empty()) return;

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
            CCPoint p = o->getPosition();
            Cell c = toCell(p, grid);
            float t = (p.x - minX) / span;
            ccColor3B tone = VoxData::sampleMultiTone(cfg, t, idx);

            if (cfg.tBlocks) {
                passOutlineAndGlow(lel, p, c, map, th, cfg, tone, idx, count);
            }
            if (cfg.detailMode > 0 || cfg.style != DecoStyle::Polos) {
                passStyle(lel, p, idx, th, cfg, tone, count);
            }
            if (cfg.enableBlackhole && cfg.style == DecoStyle::Blackhole && idx == static_cast<int>(objs.size() / 2)) {
                spawnBlackhole(lel, {p.x, p.y + 125.f}, th, cfg, count);
            }
            if (cfg.enableFish && cfg.style == DecoStyle::Reef && idx % 9 == 0) {
                for (int k = 0; k < 3 && count < cfg.objectLimit; ++k) {
                    place(lel, 1754, {p.x + (k - 1.f) * 32.f, p.y + 62.f}, 0.85f, 0.62f, 0.f, th.accent, cfg.layer + 9);
                    count++;
                }
            }
            if (cfg.hideBlocks) o->setVisible(false);
            idx++;
        }

        if (cfg.addPulse && count < cfg.objectLimit) {
            place(lel, 1006, {minX - 60.f, objs.front()->getPosition().y + 60.f}, 0.85f, 0.85f, 0.f, th.primary, cfg.layer + 12);
            count++;
        }
        ui->updateButtons();
    }

    inline void removeSelectedObjectsSafe(EditorUI* ui) {
        if (!ui) return;
        auto* sel = ui->getSelectedObjects();
        if (!sel || sel->count() == 0) return;
        auto* lel = ui->m_editorLayer ? ui->m_editorLayer : LevelEditorLayer::get();
        if (!lel) return;
        std::vector<GameObject*> toRemove;
        toRemove.reserve(sel->count());
        for (auto* obj : CCArrayExt<GameObject*>(sel)) {
            if (obj) toRemove.push_back(obj);
        }
        for (auto* obj : toRemove) {
            lel->removeObject(obj, false);
        }
        ui->updateButtons();
    }
}

static CCNode* makeGDButtonSprite(const char* text, float width, float height, const char* bg = "GJ_button_01.png", float fontScale = 0.62f) {
    auto* spr = ButtonSprite::create(text, static_cast<int>(width), true, "goldFont.fnt", bg, height, fontScale);
    if (spr) return spr;
    auto* lbl = CCLabelBMFont::create(text, "goldFont.fnt");
    lbl->setScale(fontScale * 0.7f);
    return lbl;
}

class VoxSubPopup : public CCLayerColor {
    std::vector<std::function<void(int)>> m_actions;
    void onAction(CCObject* s) {
        auto* it = typeinfo_cast<CCMenuItemSpriteExtra*>(s);
        if (!it) return;
        int idx = it->getZOrder();
        if (idx >= 0 && idx < static_cast<int>(m_actions.size())) m_actions[idx](it->getTag());
    }
protected:
    template <typename Fn>
    CCMenuItemSpriteExtra* mkBtn(CCNode* spr, Fn&& fn, int tag = 0) {
        auto* b = CCMenuItemSpriteExtra::create(spr, this, menu_selector(VoxSubPopup::onAction));
        b->setTag(tag);
        b->setZOrder(static_cast<int>(m_actions.size()));
        m_actions.push_back(std::forward<Fn>(fn));
        return b;
    }
    CCNode* createWindow(float w, float h, const char* titleText) {
        auto win = CCDirector::sharedDirector()->getWinSize();
        setContentSize(win);
        setTouchEnabled(true);
        auto* root = CCNode::create();
        root->setPosition({(win.width - w) * 0.5f, (win.height - h) * 0.5f});
        addChild(root, 1);

        auto* bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({w, h});
        bg->setPosition({w * 0.5f, h * 0.5f});
        root->addChild(bg, 0);

        auto* title = CCLabelBMFont::create(titleText, "goldFont.fnt");
        title->setScale(0.72f);
        title->setPosition({w * 0.5f, h - 26.f});
        root->addChild(title, 3);

        auto* closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        auto* closeBtn = mkBtn(closeSpr, [this](int) { removeFromParentAndCleanup(true); });
        closeBtn->setPosition({12.f, h - 12.f});
        auto* cm = CCMenu::createWithItem(closeBtn);
        cm->setPosition({0.f, 0.f});
        root->addChild(cm, 10);
        return root;
    }
};

class AllStylesPopup : public VoxSubPopup {
    VoxConfig* m_cfg = nullptr;
    std::function<void()> m_onDone;
public:
    static AllStylesPopup* create(VoxConfig& cfg, std::function<void()> onDone) {
        auto* p = new AllStylesPopup();
        if (p && p->initWithColor({0, 0, 0, 145})) {
            p->m_cfg = &cfg;
            p->m_onDone = std::move(onDone);
            p->build();
            return p;
        }
        delete p;
        return nullptr;
    }
    void build() {
        float w = 520.f, h = 300.f;
        auto* root = createWindow(w, h, VoxLoc::allStylesTitle(m_cfg->lang));
        auto* menu = CCMenu::create();
        menu->setPosition({w * 0.5f, h * 0.48f});
        const auto& ts = VoxData::themes30();
        for (size_t i = 0; i < ts.size(); ++i) {
            bool active = (static_cast<int>(i) == m_cfg->themeIdx);
            auto* spr = makeGDButtonSprite(ts[i].name, 70.f, 26.f, active ? "GJ_button_01.png" : "GJ_button_04.png", 0.40f);
            auto* btn = mkBtn(spr, [this](int idx) {
                m_cfg->themeIdx = idx;
                if (m_onDone) m_onDone();
                removeFromParentAndCleanup(true);
            }, static_cast<int>(i));
            int col = static_cast<int>(i) % 6;
            int row = static_cast<int>(i) / 6;
            btn->setPosition({(col - 2.5f) * 78.f, (2.f - row) * 35.f});
            menu->addChild(btn);
        }
        root->addChild(menu, 4);
    }
};

class StudioSettingsPopup : public VoxSubPopup {
    VoxConfig* m_cfg = nullptr;
    std::function<void()> m_onDone;
public:
    static StudioSettingsPopup* create(VoxConfig& cfg, std::function<void()> onDone) {
        auto* p = new StudioSettingsPopup();
        if (p && p->initWithColor({0, 0, 0, 145})) {
            p->m_cfg = &cfg;
            p->m_onDone = std::move(onDone);
            p->build();
            return p;
        }
        delete p;
        return nullptr;
    }
    void rebuild() {
        removeAllChildrenWithCleanup(true);
        build();
    }
    void build() {
        float w = 450.f, h = 305.f;
        auto* root = createWindow(w, h, VoxLoc::settingsTitle(m_cfg->lang));
        auto* m = CCMenu::create();
        m->setPosition({w * 0.5f, 0.f});

        auto add = [&](std::string txt, float x, float y, float bw, const char* bg, std::function<void()> fn) {
            auto* btn = mkBtn(makeGDButtonSprite(txt.c_str(), bw, 28.f, bg, 0.46f), [this, fn](int) {
                fn();
                if (m_onDone) m_onDone();
                rebuild();
            });
            btn->setPosition({x, y});
            m->addChild(btn);
        };

        add(fmt::format("3D EXTRUSION: {}", m_cfg->is3D ? "ON" : "OFF"), 0.f, 238.f, 200.f, m_cfg->is3D ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->is3D = !m_cfg->is3D; });
        add(fmt::format("LIMIT: {}", m_cfg->objectLimit), 0.f, 202.f, 165.f, "GJ_button_04.png", [this]{ m_cfg->objectLimit = (m_cfg->objectLimit >= 6000) ? 1000 : m_cfg->objectLimit + 1000; });
        add(fmt::format("LAYER: {}", m_cfg->layer), 0.f, 166.f, 125.f, "GJ_button_04.png", [this]{ m_cfg->layer = (m_cfg->layer >= 20) ? 4 : m_cfg->layer + 2; });
        add(fmt::format("GLOW: {:.2f}x", m_cfg->glowBoost), 0.f, 130.f, 145.f, "GJ_button_01.png", [this]{ m_cfg->glowBoost = (m_cfg->glowBoost >= 2.5f) ? 1.0f : m_cfg->glowBoost + 0.25f; });
        add(fmt::format("BG: {}", m_cfg->bgStyle == 0 ? "PATTERNED / ACCENT FRAME" : "DARK VOID / SOFT GLOW"), 0.f, 94.f, 290.f, "GJ_button_01.png", [this]{ m_cfg->bgStyle = (m_cfg->bgStyle + 1) % 2; });

        add("FISH",     -135.f, 52.f, 70.f, m_cfg->enableFish ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->enableFish = !m_cfg->enableFish; });
        add("B.HOLE",    -52.f, 52.f, 78.f, m_cfg->enableBlackhole ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->enableBlackhole = !m_cfg->enableBlackhole; });
        add("HIDE BLK",   42.f, 52.f, 92.f, m_cfg->hideBlocks ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->hideBlocks = !m_cfg->hideBlocks; });
        add("RESET",     142.f, 52.f, 76.f, "GJ_button_06.png", [this]{ *m_cfg = VoxConfig{}; });

        root->addChild(m, 5);
    }
};

class VoxStudioPopup : public VoxSubPopup {
    EditorUI* m_editor = nullptr;
    VoxConfig* m_cfg = nullptr;
    CCDrawNode* m_preview = nullptr;
    CCLabelBMFont* m_desc = nullptr;
    CCLabelBMFont* m_meta = nullptr;

public:
    static VoxStudioPopup* create(EditorUI* ed, VoxConfig& cfg) {
        auto* p = new VoxStudioPopup();
        if (p && p->initWithColor({0, 0, 0, 150})) {
            p->m_editor = ed;
            p->m_cfg = &cfg;
            p->build();
            return p;
        }
        delete p;
        return nullptr;
    }

    void rebuild() {
        removeAllChildrenWithCleanup(true);
        build();
    }

    void build() {
        float w = 560.f, h = 330.f;
        auto* root = createWindow(w, h, VoxLoc::studioTitle(m_cfg->lang));
        auto* menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});

        const auto& th = VoxData::themes30()[m_cfg->themeIdx % VoxData::themes30().size()];

        auto* langBtn = mkBtn(makeGDButtonSprite(VoxLoc::langLabel(m_cfg->lang), 48.f, 24.f, "GJ_button_04.png", 0.45f), [this](int) {
            m_cfg->lang = static_cast<LangId>((static_cast<int>(m_cfg->lang) + 1) % 3);
            rebuild();
        });
        langBtn->setPosition({w - 44.f, h - 26.f});
        menu->addChild(langBtn);

        auto* styleBtn = mkBtn(makeGDButtonSprite(fmt::format("STYLE: {} ({})", th.name, VoxLoc::styleShort(m_cfg->style)).c_str(), 210.f, 24.f, "GJ_button_01.png", 0.42f), [this](int) {
            if (auto* sub = AllStylesPopup::create(*m_cfg, [this]{ refresh(); })) addChild(sub, 30);
        });
        styleBtn->setPosition({w * 0.5f, h - 56.f});
        menu->addChild(styleBtn);

        const DecoStyle styles[8] = {
            DecoStyle::Polos, DecoStyle::ThreeD, DecoStyle::Coral, DecoStyle::Reef,
            DecoStyle::Anathema, DecoStyle::Blackhole, DecoStyle::Fish, DecoStyle::MultiNeon
        };
        for (int i = 0; i < 8; ++i) {
            bool active = (m_cfg->style == styles[i]);
            auto* b = mkBtn(makeGDButtonSprite(VoxLoc::styleShort(styles[i]), 62.f, 22.f, active ? "GJ_button_01.png" : "GJ_button_04.png", 0.34f), [this, styles](int idx) {
                m_cfg->style = styles[idx];
                refresh();
            }, i);
            b->setPosition({w * 0.5f + (i - 3.5f) * 66.f, h - 86.f});
            menu->addChild(b);
        }

        m_desc = CCLabelBMFont::create("", "chatFont.fnt");
        m_desc->setScale(0.75f);
        m_desc->setPosition({w * 0.5f, h - 110.f});
        root->addChild(m_desc, 4);

        m_meta = CCLabelBMFont::create("", "chatFont.fnt");
        m_meta->setScale(0.64f);
        m_meta->setOpacity(210);
        m_meta->setPosition({w * 0.5f, h - 128.f});
        root->addChild(m_meta, 4);

        auto* pBg = CCScale9Sprite::create("square02_001.png");
        pBg->setColor({10, 12, 20});
        pBg->setOpacity(235);
        pBg->setContentSize({w - 52.f, 120.f});
        pBg->setPosition({w * 0.5f, 124.f});
        root->addChild(pBg, 2);

        m_preview = CCDrawNode::create();
        m_preview->setPosition({26.f, 64.f});
        root->addChild(m_preview, 4);

        auto addBottom = [&](const char* txt, float x, float bw, const char* bg, std::function<void()> fn) {
            auto* b = mkBtn(makeGDButtonSprite(txt, bw, 28.f, bg, 0.44f), [this, fn](int) { fn(); });
            b->setPosition({x, 36.f});
            menu->addChild(b);
        };
        addBottom(VoxLoc::settingsBtn(m_cfg->lang), 82.f, 98.f, "GJ_button_04.png", [this]{
            if (auto* s = StudioSettingsPopup::create(*m_cfg, [this]{ refresh(); })) addChild(s, 30);
        });
        addBottom(m_cfg->bgOn ? "BG: ON" : "BG: OFF", 182.f, 80.f, m_cfg->bgOn ? "GJ_button_01.png" : "GJ_button_04.png", [this]{
            m_cfg->bgOn = !m_cfg->bgOn;
            rebuild();
        });
        addBottom("BG STYLE", 274.f, 84.f, "GJ_button_04.png", [this]{
            m_cfg->bgStyle = (m_cfg->bgStyle + 1) % 2;
            refresh();
        });
        addBottom(VoxLoc::clearBtn(m_cfg->lang), 372.f, 96.f, "GJ_button_06.png", [this]{
            VoxEngine::removeSelectedObjectsSafe(m_editor);
            refresh();
        });
        addBottom(VoxLoc::decorateBtn(m_cfg->lang), 482.f, 106.f, "GJ_button_01.png", [this]{
            if (m_editor && m_cfg) VoxEngine::apply(m_editor, *m_cfg);
            removeFromParentAndCleanup(true);
        });

        root->addChild(menu, 6);
        refresh();
    }

    void refresh() {
        const auto& th = VoxData::themes30()[m_cfg->themeIdx % VoxData::themes30().size()];
        if (m_desc) m_desc->setString(fmt::format("{}: {}", th.name, VoxData::themeDesc(th, m_cfg->lang)).c_str());
        if (m_meta) {
            m_meta->setString(fmt::format(
                "Style: {} | Limit: {} | Layer: {} | Fish: {} | B.Hole: {}",
                VoxLoc::styleShort(m_cfg->style), m_cfg->objectLimit, m_cfg->layer,
                m_cfg->enableFish ? "ON" : "OFF", m_cfg->enableBlackhole ? "ON" : "OFF"
            ).c_str());
        }

        if (!m_preview) return;
        m_preview->clear();
        float pw = 508.f, ph = 120.f;

        auto* sel = m_editor ? m_editor->getSelectedObjects() : nullptr;
        if (!sel || sel->count() == 0) {
            auto* hint = CCLabelBMFont::create(VoxLoc::previewEmpty(m_cfg->lang), "chatFont.fnt");
            hint->setScale(0.75f);
            hint->setPosition({pw * 0.5f, ph * 0.5f});
            hint->setTag(999);
            m_preview->removeChildByTag(999);
            m_preview->addChild(hint);
            return;
        }
        m_preview->removeChildByTag(999);

        float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
        for (auto* o : CCArrayExt<GameObject*>(sel)) {
            if (!o) continue;
            auto p = o->getPosition();
            minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
            minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
        }
        float spanX = std::max(60.f, maxX - minX + 60.f);
        float spanY = std::max(60.f, maxY - minY + 60.f);
        float scale = std::min((pw - 40.f) / spanX, (ph - 26.f) / spanY);
        float ox = (pw - spanX * scale) * 0.5f + 30.f * scale;
        float oy = (ph - spanY * scale) * 0.5f + 30.f * scale;

        ccColor4F edge{th.accent.r / 255.f, th.accent.g / 255.f, th.accent.b / 255.f, 0.98f};
        ccColor4F fill{th.primary.r / 255.f, th.primary.g / 255.f, th.primary.b / 255.f, 0.30f};
        float half = 15.f * scale;
        for (auto* o : CCArrayExt<GameObject*>(sel)) {
            if (!o) continue;
            auto p = o->getPosition();
            float cx = (p.x - minX) * scale + ox;
            float cy = (p.y - minY) * scale + oy;
            CCPoint pts[4] = {{cx - half, cy - half}, {cx + half, cy - half}, {cx + half, cy + half}, {cx - half, cy + half}};
            m_preview->drawPolygon(pts, 4, fill, 1.4f, edge);
        }
    }
};

class FloatingVoxButton : public CCLayer {
    EditorUI* m_editor = nullptr;
    CCNode* m_btn = nullptr;
    CCPoint m_touchStart;
    CCPoint m_btnStart;
    bool m_dragging = false;
    bool m_touchInside = false;

public:
    static FloatingVoxButton* create(EditorUI* ed) {
        auto* r = new FloatingVoxButton();
        if (r && r->init()) {
            r->m_editor = ed;
            r->setup();
            return r;
        }
        delete r;
        return nullptr;
    }

    void setup() {
        setTouchEnabled(true);
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto* spr = CCSprite::createWithSpriteFrameName("GJ_circleButton_001.png");
        if (!spr) spr = CCSprite::create();
        auto* v = CCLabelBMFont::create("V", "bigFont.fnt");
        v->setColor({255, 88, 200});
        v->setScale(0.95f);
        if (spr->getContentSize().width > 1.f) {
            v->setPosition(spr->getContentSize() * 0.5f);
            spr->addChild(v);
            m_btn = spr;
        } else {
            m_btn = v;
        }

        float savedX = Mod::get()->getSavedValue<float>("vox_btn_x", win.width - 115.f);
        float savedY = Mod::get()->getSavedValue<float>("vox_btn_y", win.height - 64.f);
        m_btn->setPosition({
            std::clamp(savedX, 28.f, win.width - 28.f),
            std::clamp(savedY, 28.f, win.height - 28.f)
        });
        addChild(m_btn, 1);
    }

    void registerWithTouchDispatcher() override {
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -500, true);
    }

    void onExit() override {
        CCDirector::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
        CCLayer::onExit();
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (!m_btn || !isVisible()) return false;
        CCPoint p = touch->getLocation();
        CCPoint bp = m_btn->getPosition();
        float dx = p.x - bp.x;
        float dy = p.y - bp.y;
        if ((dx * dx + dy * dy) <= (34.f * 34.f)) {
            m_touchInside = true;
            m_dragging = false;
            m_touchStart = p;
            m_btnStart = bp;
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_touchInside || !m_btn) return;
        CCPoint p = touch->getLocation();
        float dx = p.x - m_touchStart.x;
        float dy = p.y - m_touchStart.y;
        if ((dx * dx + dy * dy) > (8.f * 8.f)) m_dragging = true;
        if (m_dragging) {
            auto win = CCDirector::sharedDirector()->getWinSize();
            float nx = std::clamp(m_btnStart.x + dx, 28.f, win.width - 28.f);
            float ny = std::clamp(m_btnStart.y + dy, 28.f, win.height - 28.f);
            m_btn->setPosition({nx, ny});
        }
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        if (m_touchInside && m_btn) {
            if (m_dragging) {
                auto pos = m_btn->getPosition();
                Mod::get()->setSavedValue<float>("vox_btn_x", pos.x);
                Mod::get()->setSavedValue<float>("vox_btn_y", pos.y);
            } else if (m_editor) {
                static VoxConfig cfg;
                if (auto* pop = VoxStudioPopup::create(m_editor, cfg)) {
                    m_editor->addChild(pop, 500);
                }
            }
        }
        m_touchInside = false;
        m_dragging = false;
    }
};

class $modify(VoxEditorUI, EditorUI) {
    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;
        if (auto* floater = FloatingVoxButton::create(this)) {
            addChild(floater, 450);
        }
        return true;
    }
};
