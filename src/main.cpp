#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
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

enum class ObjectKind {
    Block = 0,
    Slope,
    Spike,
    Saw,
    Orb,
    Pad,
    Portal,
    Other
};

struct ThemePreset30 {
    int id;
    const char* name;
    ccColor3B primary;
    ccColor3B secondary;
    ccColor3B accent;
    ccColor3B glow;
    const char* descID;
    const char* descEN;
    const char* descRU;
    int patternMode;
    float baseGlowScale;
    float rimThickness;
};

struct VoxConfig {
    DecoStyle style = DecoStyle::MultiNeon;
    LangId lang = LangId::ID;

    int themeIdx = 16;
    int layer = 6;
    int objectLimit = 2200;
    float glowBoost = 1.35f;
    float detailScale = 1.0f;
    float blackholeRadius = 64.f;
    float fishSpread = 34.f;

    bool is3D = false;
    bool bgOn = true;
    bool hideBlocks = false;
    bool hideSlopes = false;
    bool hideHazards = false;
    bool enableFish = true;
    bool enableBlackhole = true;
    bool continuousBlend = true;
    bool addPulse = false;
    bool addRotate = false;
    bool tagCreatedObjects = true;

    bool tBlocks = true;
    bool tSlopes = true;
    bool tSpikes = true;
    bool tSaws = true;
    bool tOrbs = true;

    int detailMode = 2;
    int patternMode = 0;
    int bgStyle = 0;
};

struct VoxTrackEntry {
    int objId;
    float x;
    float y;
    int zOrder;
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

    inline const char* undoVoxBtn(LangId l) {
        if (l == LangId::RU) return "ОТКАТ VOX";
        if (l == LangId::EN) return "UNDO VOX";
        return "UNDO VOX";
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

    inline const char* styleDesc(DecoStyle s, LangId l) {
        switch (s) {
            case DecoStyle::Polos:
                if (l == LangId::RU) return "Базовый контур без лишних эффектов";
                if (l == LangId::EN) return "Clean base trim without extra layers";
                return "Trim dasar bersih tanpa efek berlebih";
            case DecoStyle::ThreeD:
                if (l == LangId::RU) return "Объёмный сдвиг и теневая глубина";
                if (l == LangId::EN) return "Extruded offset depth and shadow rim";
                return "Kedalaman ekstrusi 3D & bayangan";
            case DecoStyle::Coral:
                if (l == LangId::RU) return "Органические коралловые акценты";
                if (l == LangId::EN) return "Organic coral accents on edges";
                return "Aksen karang organik di tepi blok";
            case DecoStyle::Reef:
                if (l == LangId::RU) return "Рифовое свечение и стайки рыб";
                if (l == LangId::EN) return "Reef glow bands with optional fish";
                return "Glow terumbu & opsi kawanan ikan";
            case DecoStyle::Anathema:
                if (l == LangId::RU) return "Тёмный контраст и алое ядро";
                if (l == LangId::EN) return "Dark void depth with crimson core";
                return "Kedalaman gelap & inti merah tua";
            case DecoStyle::Blackhole:
                if (l == LangId::RU) return "Кольцо аккреции и центр пустоты";
                if (l == LangId::EN) return "Accretion ring and void center";
                return "Cincin akresi & pusat blackhole";
            case DecoStyle::Fish:
                if (l == LangId::RU) return "Акцент на стайках рыб и волнах";
                if (l == LangId::EN) return "Schooling fish highlights and waves";
                return "Fokus kawanan ikan & gelombang";
            case DecoStyle::MultiNeon:
                if (l == LangId::RU) return "Плавный градиент нескольких неонов";
                if (l == LangId::EN) return "Smooth multi-tone neon gradient";
                return "Gradien multi-neon halus lintas blok";
        }
        return "";
    }
}

namespace VoxData {
    inline const std::vector<ThemePreset30>& themes30() {
        static const std::vector<ThemePreset30> t = {
            {1,  "MODERN",    {240, 240, 250}, {85, 90, 120},   {110, 225, 255}, {140, 210, 255}, "Blok modern bersih & outline neon tajam", "Clean modern blocks & crisp neon outlines", "Чистые современные блоки и неон", 0, 0.90f, 0.16f},
            {2,  "TECH",      {55, 235, 195},  {24, 95, 105},   {170, 255, 235}, {75, 235, 210},  "Jalur sirkuit & sudut mekanis", "Circuit lines & mechanical corner trims", "Линии схем и техно-рамки", 2, 0.95f, 0.18f},
            {3,  "HELL",      {255, 58, 48},   {120, 18, 22},   {255, 185, 75},  {255, 90, 50},   "Glow merah membara & aksen hazard", "Blazing crimson glow & jagged hazard trims", "Огненное свечение и рамки", 1, 1.05f, 0.18f},
            {4,  "CYBER",     {255, 68, 200},  {52, 220, 255},  {255, 210, 245}, {230, 95, 255},  "Strip neon cyberpunk dua arah", "Cyberpunk dual-tone neon strips & grids", "Киберпанк неон и сетка", 3, 1.05f, 0.17f},
            {5,  "VOID",      {165, 95, 255},  {48, 22, 96},    {225, 195, 255}, {145, 75, 255},  "Inti void gelap & glow ungu metalik", "Dark void core with metallic violet glow", "Тёмная пустота и фиолетовый неон", 4, 0.95f, 0.16f},
            {6,  "ABYSSAL",   {42, 145, 255},  {16, 42, 95},    {145, 235, 255}, {65, 165, 255},  "Kedalaman laut dalam & sorotan tipis", "Deep abyssal glow & floating highlights", "Глубокое свечение бездны", 1, 0.98f, 0.17f},
            {7,  "GLOW",      {125, 255, 95},  {35, 130, 55},   {220, 255, 185}, {145, 255, 115}, "Bloom berlapis & border tegas", "Multi-layer soft bloom & sharp border", "Мягкое свечение и контур", 0, 1.12f, 0.17f},
            {8,  "CIRCUIT",   {32, 245, 155},  {16, 75, 145},   {120, 255, 220}, {50, 235, 175},  "Jalur sirkuit & node berdenyut", "Tech circuit paths & pulse nodes", "Схемы и пульсирующие узлы", 2, 0.96f, 0.17f},
            {9,  "MOONLIT",   {155, 185, 255}, {48, 58, 108},   {235, 242, 255}, {165, 195, 255}, "Rim cahaya bulan & isi gelap halus", "Cool moonlight rim & subtle dark fill", "Лунный контур и тёмный центр", 0, 0.88f, 0.15f},
            {10, "SKYLINE",   {255, 150, 95},  {98, 42, 118},   {255, 225, 150}, {255, 140, 120}, "Garis cakrawala & aksen vertikal", "Horizon strips & vertical accent bars", "Горизонт и вертикальные полосы", 5, 0.95f, 0.16f},
            {11, "FORTRESS",  {175, 185, 205}, {65, 72, 92},    {235, 240, 250}, {160, 175, 200}, "Bingkai benteng tebal & sudut kuat", "Heavy stone frames & braced corners", "Массивные рамки крепости", 5, 0.85f, 0.21f},
            {12, "FROST",     {95, 225, 255},  {32, 102, 175},  {230, 250, 255}, {120, 230, 255}, "Bevel es & tepi kristal", "Icy bevels & crystalline top rims", "Ледяные грани и блеск", 0, 0.95f, 0.16f},
            {13, "VOLTAGE",   {255, 225, 55},  {65, 95, 195},   {175, 240, 255}, {255, 215, 85},  "Bar listrik & kontras tinggi", "Electric spark bars & high-contrast glow", "Высокое напряжение и контраст", 3, 1.05f, 0.17f},
            {14, "CANDY",     {255, 95, 190},  {185, 48, 145},  {255, 215, 240}, {255, 125, 205}, "Blok pastel-neon berlapis", "Vibrant pastel-neon layered blocks", "Яркие неоновые слои", 3, 1.02f, 0.17f},
            {15, "NEON",      {255, 62, 165},  {138, 72, 255},  {35, 232, 255},  {210, 85, 255},  "Gradien multi-neon & outline tajam", "Full multi-neon gradient & razor outlines", "Мульти-неон и чёткие края", 3, 1.10f, 0.17f},
            {16, "NIGHTMARE", {235, 42, 82},   {72, 12, 32},    {255, 130, 150}, {210, 35, 75},   "Outline gelap & denyut merah", "Dark oppressive outline & crimson pulse", "Тёмный контур и красный пульс", 4, 0.95f, 0.18f},
            {17, "REACTOR",   {118, 255, 62},  {22, 82, 28},    {205, 255, 140}, {120, 255, 85},  "Batang reaktor & lantai hazard", "Toxic fuel rods & hazard-striped floors", "Реактор и полосы опасности", 2, 1.02f, 0.17f},
            {18, "GILDED",    {255, 205, 78},  {125, 84, 24},   {255, 242, 180}, {255, 195, 95},  "Tepi emas & inti gelap mewah", "Ornate gold rims & royal dark core", "Золотые края и тёмный центр", 5, 0.92f, 0.18f},
            {19, "STONE",     {170, 175, 185}, {72, 75, 85},    {225, 228, 235}, {150, 158, 172}, "Lapisan batu & border pahat", "Layered rock plates & carved borders", "Каменные плиты и грани", 5, 0.84f, 0.19f},
            {20, "SOLAR",     {255, 145, 45},  {155, 48, 18},   {255, 225, 110}, {255, 155, 60},  "Flare surya & inti hangat", "Radiant solar flare edges & warm core", "Солнечные края и тепло", 1, 1.06f, 0.17f},
            {21, "INFERNO",   {255, 78, 35},   {115, 22, 12},   {255, 198, 78},  {255, 95, 40},   "Bara api & celah menyala", "Scorched embers & bright molten seams", "Раскалённые угли и швы", 1, 1.08f, 0.18f},
            {22, "THORN",     {155, 235, 75},  {48, 92, 24},    {220, 255, 155}, {145, 225, 80},  "Aksen duri & tepi tajam", "Sharp vine trims & spiked edges", "Острые шипы и рамки", 2, 0.94f, 0.17f},
            {23, "WHITEOUT",  {235, 242, 255}, {120, 132, 158}, {255, 255, 255}, {210, 225, 255}, "Rim terang minimalis & glow lembut", "Minimalist bright rim & soft frost glow", "Светлый контур и мягкий свет", 4, 0.92f, 0.15f},
            {24, "PULSEGRID", {72, 245, 255},  {145, 65, 255},  {255, 125, 220}, {95, 215, 255},  "Grid tersinkron & persimpangan nyala", "Synced grid bars & glowing intersections", "Синхронная сетка и узлы", 2, 1.02f, 0.17f},
            {25, "RETROWAVE", {255, 92, 185},  {112, 48, 215},  {255, 210, 95},  {235, 95, 210},  "Cakrawala retro 80-an & garis grid", "80s magenta-violet horizon & grid lines", "Ретро-горизонт и сетка", 3, 1.02f, 0.17f},
            {26, "CELESTIAL", {195, 210, 255}, {78, 52, 155},   {255, 235, 195}, {180, 195, 255}, "Rim bintang & halo kosmik", "Starlit rims & cosmic halo accents", "Звёздные края и ореол", 0, 0.98f, 0.16f},
            {27, "CORAL",     {255, 118, 138}, {145, 38, 82},   {255, 215, 185}, {255, 125, 155}, "Siluet karang organik & glow hangat", "Organic reef silhouettes & warm glow", "Коралловые силуэты и свет", 1, 0.98f, 0.17f},
            {28, "REEF",      {24, 240, 200},  {16, 120, 185},  {155, 255, 180}, {45, 230, 205},  "Bingkai terumbu & aksen ikan", "Oceanic reef frames & swimming accents", "Рифовые рамки и акценты", 1, 1.00f, 0.17f},
            {29, "ANATHEMA",  {255, 42, 88},   {110, 14, 34},   {255, 160, 62},  {235, 48, 95},   "Kedalaman gelap & rim merah tua", "Heavy dark depth with crimson rim glow", "Глубокая тьма и алый контур", 4, 0.96f, 0.18f},
            {30, "BLACKHOLE", {255, 78, 148},  {88, 24, 125},   {255, 190, 225}, {225, 85, 165},  "Cincin akresi & outline void", "Accretion ring core & void outlines", "Кольцо аккреции и пустота", 4, 1.02f, 0.17f},
        };
        return t;
    }

    inline const ThemePreset30& getTheme(int idx) {
        const auto& ts = themes30();
        int safeIdx = static_cast<int>(idx % static_cast<int>(ts.size()));
        if (safeIdx < 0) safeIdx += static_cast<int>(ts.size());
        return ts[static_cast<size_t>(safeIdx)];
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

    inline ccColor3B sampleTone(const VoxConfig& cfg, float progress, int idx) {
        const auto& th = getTheme(cfg.themeIdx);
        if (cfg.style != DecoStyle::MultiNeon) {
            return (idx % 2 == 0) ? th.primary : th.accent;
        }
        ccColor3B c1 = th.primary;
        ccColor3B c2 = th.secondary;
        ccColor3B c3 = th.accent;
        float phase = std::fmod(progress * 2.f + idx * 0.15f, 3.f);
        if (phase < 0.f) phase += 3.f;
        if (phase < 1.f) return lerpColor(c1, c2, phase);
        if (phase < 2.f) return lerpColor(c2, c3, phase - 1.f);
        return lerpColor(c3, c1, phase - 2.f);
    }
}

namespace VoxTracker {
    inline std::vector<VoxTrackEntry>& history() {
        static std::vector<VoxTrackEntry> entries;
        return entries;
    }

    inline void record(int objId, CCPoint pos, int z) {
        auto& h = history();
        if (h.size() > 16000) {
            h.erase(h.begin(), h.begin() + 4000);
        }
        h.push_back({objId, pos.x, pos.y, z});
    }

    inline void clearHistory() {
        history().clear();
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

    inline ObjectKind classifyObject(GameObject* obj) {
        if (!obj) return ObjectKind::Other;
        int id = obj->m_objectID;
        if (id >= 1 && id <= 50) return ObjectKind::Block;
        if (id >= 61 && id <= 74) return ObjectKind::Slope;
        if (id == 8 || id == 39 || id == 103 || id == 1892) return ObjectKind::Spike;
        if (id == 100 || id == 183 || id == 678) return ObjectKind::Saw;
        if (id == 36 || id == 84 || id == 141 || id == 1022 || id == 1333) return ObjectKind::Orb;
        if (id == 35 || id == 67 || id == 1332 || id == 140) return ObjectKind::Pad;
        if (id >= 10 && id <= 13 || id == 45 || id == 46 || id == 286) return ObjectKind::Portal;
        return ObjectKind::Other;
    }

    inline GameObject* place(LevelEditorLayer* lel, int id, CCPoint pos, float sx, float sy, float rot, ccColor3B col, int z, bool track = true) {
        if (!lel) return nullptr;
        auto* o = lel->createObject(id, pos, false);
        if (!o) return nullptr;
        o->setScaleX(sx);
        o->setScaleY(sy);
        o->setRotation(rot);
        o->setColor(col);
        o->setZOrder(z);
        if (auto* spr = typeinfo_cast<CCSprite*>(o)) spr->setColor(col);
        if (track) VoxTracker::record(id, pos, z);
        return o;
    }

    inline void applyBlockPass(LevelEditorLayer* lel, CCPoint p, Cell c, const std::unordered_set<Cell, CellHash>& map,
                               const ThemePreset30& th, const VoxConfig& cfg, ccColor3B tone, int idx, int& count) {
        const float grid = 30.f;
        bool right = cfg.continuousBlend && map.count({c.gx + 1, c.gy}) > 0;
        bool left  = cfg.continuousBlend && map.count({c.gx - 1, c.gy}) > 0;
        bool top   = cfg.continuousBlend && map.count({c.gx, c.gy + 1}) > 0;
        bool bot   = cfg.continuousBlend && map.count({c.gx, c.gy - 1}) > 0;
        float rim = th.rimThickness * cfg.detailScale;

        if (!top && count < cfg.objectLimit) {
            place(lel, 1752, {p.x, p.y + grid * 0.45f}, 0.96f, rim, 0.f, th.accent, cfg.layer + 4, cfg.tagCreatedObjects);
            count++;
        }
        if (!bot && count < cfg.objectLimit) {
            place(lel, 1752, {p.x, p.y - grid * 0.45f}, 0.96f, rim, 0.f, tone, cfg.layer + 3, cfg.tagCreatedObjects);
            count++;
        }
        if (!left && count < cfg.objectLimit) {
            place(lel, 1752, {p.x - grid * 0.45f, p.y}, rim, 0.96f, 0.f, th.primary, cfg.layer + 3, cfg.tagCreatedObjects);
            count++;
        }
        if (!right && count < cfg.objectLimit) {
            place(lel, 1752, {p.x + grid * 0.45f, p.y}, rim, 0.96f, 0.f, th.accent, cfg.layer + 3, cfg.tagCreatedObjects);
            count++;
        }
        if (count < cfg.objectLimit) {
            float gScale = th.baseGlowScale * cfg.glowBoost;
            place(lel, 1753, p, gScale, gScale, 0.f, th.glow, cfg.layer, cfg.tagCreatedObjects);
            count++;
        }
        if (cfg.detailMode >= 2 && !top && (idx % 2 == 0) && count < cfg.objectLimit) {
            place(lel, 1752, {p.x, p.y + grid * 0.22f}, 0.48f * cfg.detailScale, 0.12f, 0.f, th.secondary, cfg.layer + 2, cfg.tagCreatedObjects);
            count++;
        }
    }

    inline void applySlopePass(LevelEditorLayer* lel, CCPoint p, const ThemePreset30& th, const VoxConfig& cfg, ccColor3B tone, int& count) {
        if (count < cfg.objectLimit) {
            place(lel, 1752, {p.x, p.y + 10.f}, 0.85f * cfg.detailScale, 0.14f, 25.f, th.accent, cfg.layer + 4, cfg.tagCreatedObjects);
            count++;
        }
        if (count < cfg.objectLimit) {
            place(lel, 1753, p, 0.72f * cfg.glowBoost, 0.72f * cfg.glowBoost, 0.f, tone, cfg.layer + 1, cfg.tagCreatedObjects);
            count++;
        }
    }

    inline void applyHazardPass(LevelEditorLayer* lel, CCPoint p, ObjectKind kind, const ThemePreset30& th, const VoxConfig& cfg, ccColor3B tone, int& count) {
        if (kind == ObjectKind::Spike) {
            if (count < cfg.objectLimit) {
                place(lel, 1753, {p.x, p.y + 4.f}, 0.65f * cfg.glowBoost, 0.65f * cfg.glowBoost, 0.f, th.accent, cfg.layer + 3, cfg.tagCreatedObjects);
                count++;
            }
        } else if (kind == ObjectKind::Saw) {
            if (count < cfg.objectLimit) {
                place(lel, 1753, p, 1.10f * cfg.glowBoost, 1.10f * cfg.glowBoost, 0.f, tone, cfg.layer + 3, cfg.tagCreatedObjects);
                count++;
            }
        }
    }

    inline void applyOrbPadPass(LevelEditorLayer* lel, CCPoint p, const ThemePreset30& th, const VoxConfig& cfg, ccColor3B tone, int& count) {
        if (count < cfg.objectLimit) {
            place(lel, 1753, p, 0.78f * cfg.glowBoost, 0.78f * cfg.glowBoost, 0.f, tone, cfg.layer + 4, cfg.tagCreatedObjects);
            count++;
        }
        if (cfg.detailMode >= 1 && count < cfg.objectLimit) {
            place(lel, 1752, p, 0.45f, 0.45f, 45.f, th.accent, cfg.layer + 5, cfg.tagCreatedObjects);
            count++;
        }
    }

    inline void applyStyleExtras(LevelEditorLayer* lel, CCPoint p, int idx, int total, const ThemePreset30& th, const VoxConfig& cfg, ccColor3B tone, int& count) {
        if (cfg.is3D && count < cfg.objectLimit) {
            place(lel, 1752, {p.x + 8.f, p.y - 8.f}, 0.82f, 0.82f, 0.f, th.secondary, cfg.layer - 2, cfg.tagCreatedObjects);
            count++;
        }

        if (cfg.style == DecoStyle::Coral && (idx % 3 == 0) && count < cfg.objectLimit) {
            place(lel, 1752, {p.x, p.y + 22.f}, 0.55f * cfg.detailScale, 0.35f, (idx % 2 == 0) ? 20.f : -20.f, tone, cfg.layer + 5, cfg.tagCreatedObjects);
            count++;
        }

        if (cfg.style == DecoStyle::Anathema && count < cfg.objectLimit) {
            place(lel, 1888, p, 0.92f * cfg.glowBoost, 0.92f * cfg.glowBoost, 0.f, {255, 42, 88}, cfg.layer + 2, cfg.tagCreatedObjects);
            count++;
        }

        if (cfg.enableBlackhole && cfg.style == DecoStyle::Blackhole && idx == total / 2) {
            const int segs = 12;
            for (int i = 0; i < segs && count < cfg.objectLimit; ++i) {
                float a = (static_cast<float>(i) / segs) * 6.2831853f;
                CCPoint ringPos{p.x + std::cos(a) * cfg.blackholeRadius, p.y + 90.f + std::sin(a) * (cfg.blackholeRadius * 0.34f)};
                place(lel, 1753, ringPos, 0.85f, 0.35f, -a * 57.2958f, th.primary, cfg.layer + 6, cfg.tagCreatedObjects);
                count++;
            }
        }

        if (cfg.enableFish && (cfg.style == DecoStyle::Fish || cfg.style == DecoStyle::Reef) && (idx % 8 == 0) && count < cfg.objectLimit) {
            place(lel, 1754, {p.x, p.y + 56.f + cfg.fishSpread * 0.2f}, 0.85f, 0.6f, 0.f, th.accent, cfg.layer + 6, cfg.tagCreatedObjects);
            count++;
        }
    }

    inline void apply(EditorUI* ui, const VoxConfig& cfg) {
        if (!ui) return;
        auto* lel = ui->m_editorLayer ? ui->m_editorLayer : LevelEditorLayer::get();
        if (!lel) return;
        auto* sel = ui->getSelectedObjects();
        if (!sel || sel->count() == 0) return;

        const auto& th = VoxData::getTheme(cfg.themeIdx);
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

        int count = 0;
        int idx = 0;
        int total = static_cast<int>(objs.size());

        for (auto* o : objs) {
            if (count >= cfg.objectLimit) break;
            CCPoint p = o->getPosition();
            Cell c = toCell(p, grid);
            float t = (p.x - minX) / span;
            ccColor3B tone = VoxData::sampleTone(cfg, t, idx);
            ObjectKind kind = classifyObject(o);

            switch (kind) {
                case ObjectKind::Block:
                    if (cfg.tBlocks) applyBlockPass(lel, p, c, map, th, cfg, tone, idx, count);
                    if (cfg.hideBlocks) o->setVisible(false);
                    break;
                case ObjectKind::Slope:
                    if (cfg.tSlopes) applySlopePass(lel, p, th, cfg, tone, count);
                    if (cfg.hideSlopes) o->setVisible(false);
                    break;
                case ObjectKind::Spike:
                case ObjectKind::Saw:
                    if (cfg.tSpikes || cfg.tSaws) applyHazardPass(lel, p, kind, th, cfg, tone, count);
                    if (cfg.hideHazards) o->setVisible(false);
                    break;
                case ObjectKind::Orb:
                case ObjectKind::Pad:
                    if (cfg.tOrbs) applyOrbPadPass(lel, p, th, cfg, tone, count);
                    break;
                default:
                    if (cfg.tBlocks) applyBlockPass(lel, p, c, map, th, cfg, tone, idx, count);
                    break;
            }

            applyStyleExtras(lel, p, idx, total, th, cfg, tone, count);
            idx++;
        }

        if (cfg.addPulse && count < cfg.objectLimit) {
            place(lel, 1006, {minX - 45.f, objs.front()->getPosition().y + 45.f}, 0.8f, 0.8f, 0.f, th.primary, cfg.layer + 8, cfg.tagCreatedObjects);
            count++;
        }
        if (cfg.addRotate && count < cfg.objectLimit) {
            place(lel, 1346, {minX - 45.f, objs.front()->getPosition().y + 75.f}, 0.8f, 0.8f, 0.f, th.accent, cfg.layer + 8, cfg.tagCreatedObjects);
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

    inline void undoTrackedVoxObjects(EditorUI* ui, int batchSize = 350) {
        if (!ui) return;
        auto* lel = ui->m_editorLayer ? ui->m_editorLayer : LevelEditorLayer::get();
        if (!lel) return;
        auto& hist = VoxTracker::history();
        if (hist.empty()) return;

        auto* allObjs = lel->m_objects;
        if (!allObjs) return;

        std::unordered_map<std::int64_t, int> targetCounts;
        int popped = 0;
        while (!hist.empty() && popped < batchSize) {
            auto entry = hist.back();
            hist.pop_back();
            std::int64_t key = (static_cast<std::int64_t>(std::lround(entry.x * 2.f)) << 32) ^
                               (static_cast<std::int64_t>(std::lround(entry.y * 2.f)) & 0xffffffffLL);
            targetCounts[key]++;
            popped++;
        }

        std::vector<GameObject*> toDelete;
        for (auto* obj : CCArrayExt<GameObject*>(allObjs)) {
            if (!obj) continue;
            auto pos = obj->getPosition();
            std::int64_t key = (static_cast<std::int64_t>(std::lround(pos.x * 2.f)) << 32) ^
                               (static_cast<std::int64_t>(std::lround(pos.y * 2.f)) & 0xffffffffLL);
            auto it = targetCounts.find(key);
            if (it != targetCounts.end() && it->second > 0 && obj->m_objectID >= 1000) {
                toDelete.push_back(obj);
                it->second--;
            }
        }

        for (auto* obj : toDelete) {
            lel->removeObject(obj, false);
        }
        ui->updateButtons();
    }
}

static CCNode* makeGDButtonSprite(const char* text, float width, float height, const char* bg = "GJ_button_01.png", float fontScale = 0.58f) {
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
        title->setScale(0.68f);
        title->setPosition({w * 0.5f, h - 25.f});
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
        if (p && p->initWithColor({0, 0, 0, 150})) {
            p->m_cfg = &cfg;
            p->m_onDone = std::move(onDone);
            p->build();
            return p;
        }
        delete p;
        return nullptr;
    }

    void build() {
        float w = 540.f, h = 310.f;
        auto* root = createWindow(w, h, VoxLoc::allStylesTitle(m_cfg->lang));
        auto* menu = CCMenu::create();
        menu->setPosition({w * 0.5f, h * 0.48f});

        const auto& ts = VoxData::themes30();
        for (size_t i = 0; i < ts.size(); ++i) {
            bool active = (static_cast<int>(i) == m_cfg->themeIdx);
            auto* spr = makeGDButtonSprite(ts[i].name, 74.f, 26.f, active ? "GJ_button_01.png" : "GJ_button_04.png", 0.39f);
            auto* btn = mkBtn(spr, [this](int idx) {
                m_cfg->themeIdx = idx;
                if (m_onDone) m_onDone();
                removeFromParentAndCleanup(true);
            }, static_cast<int>(i));
            int col = static_cast<int>(i) % 6;
            int row = static_cast<int>(i) / 6;
            btn->setPosition({(col - 2.5f) * 81.f, (2.f - row) * 36.f});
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
        if (p && p->initWithColor({0, 0, 0, 150})) {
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
        float w = 480.f, h = 325.f;
        auto* root = createWindow(w, h, VoxLoc::settingsTitle(m_cfg->lang));
        auto* m = CCMenu::create();
        m->setPosition({w * 0.5f, 0.f});

        auto add = [&](std::string txt, float x, float y, float bw, const char* bg, std::function<void()> fn) {
            auto* btn = mkBtn(makeGDButtonSprite(txt.c_str(), bw, 27.f, bg, 0.44f), [this, fn](int) {
                fn();
                if (m_onDone) m_onDone();
                rebuild();
            });
            btn->setPosition({x, y});
            m->addChild(btn);
        };

        add(fmt::format("3D EXTRUSION: {}", m_cfg->is3D ? "ON" : "OFF"), -110.f, 255.f, 185.f, m_cfg->is3D ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->is3D = !m_cfg->is3D; });
        add(fmt::format("BLEND: {}", m_cfg->continuousBlend ? "ON" : "OFF"), 110.f, 255.f, 170.f, m_cfg->continuousBlend ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->continuousBlend = !m_cfg->continuousBlend; });

        add(fmt::format("LIMIT: {}", m_cfg->objectLimit), -110.f, 218.f, 165.f, "GJ_button_04.png", [this]{ m_cfg->objectLimit = (m_cfg->objectLimit >= 6000) ? 1000 : m_cfg->objectLimit + 800; });
        add(fmt::format("LAYER: {}", m_cfg->layer), 110.f, 218.f, 140.f, "GJ_button_04.png", [this]{ m_cfg->layer = (m_cfg->layer >= 20) ? 4 : m_cfg->layer + 2; });

        add(fmt::format("GLOW: {:.2f}x", m_cfg->glowBoost), -110.f, 181.f, 155.f, "GJ_button_01.png", [this]{ m_cfg->glowBoost = (m_cfg->glowBoost >= 2.0f) ? 0.85f : m_cfg->glowBoost + 0.25f; });
        add(fmt::format("DETAIL: {:.2f}x", m_cfg->detailScale), 110.f, 181.f, 165.f, "GJ_button_04.png", [this]{ m_cfg->detailScale = (m_cfg->detailScale >= 1.6f) ? 0.7f : m_cfg->detailScale + 0.3f; });

        add(fmt::format("PULSE: {}", m_cfg->addPulse ? "ON" : "OFF"), -110.f, 144.f, 155.f, m_cfg->addPulse ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->addPulse = !m_cfg->addPulse; });
        add(fmt::format("ROTATE: {}", m_cfg->addRotate ? "ON" : "OFF"), 110.f, 144.f, 160.f, m_cfg->addRotate ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->addRotate = !m_cfg->addRotate; });

        add("BLK",      -175.f, 102.f, 64.f, m_cfg->tBlocks ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->tBlocks = !m_cfg->tBlocks; });
        add("SLP",      -102.f, 102.f, 64.f, m_cfg->tSlopes ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->tSlopes = !m_cfg->tSlopes; });
        add("SPK",       -29.f, 102.f, 64.f, m_cfg->tSpikes ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->tSpikes = !m_cfg->tSpikes; });
        add("SAW",        44.f, 102.f, 64.f, m_cfg->tSaws ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->tSaws = !m_cfg->tSaws; });
        add("ORB",       117.f, 102.f, 64.f, m_cfg->tOrbs ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->tOrbs = !m_cfg->tOrbs; });

        add("FISH",     -155.f, 56.f, 76.f, m_cfg->enableFish ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->enableFish = !m_cfg->enableFish; });
        add("B.HOLE",    -65.f, 56.f, 84.f, m_cfg->enableBlackhole ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->enableBlackhole = !m_cfg->enableBlackhole; });
        add("HIDE BLK",   34.f, 56.f, 96.f, m_cfg->hideBlocks ? "GJ_button_01.png" : "GJ_button_04.png", [this]{ m_cfg->hideBlocks = !m_cfg->hideBlocks; });
        add("RESET",     142.f, 56.f, 84.f, "GJ_button_06.png", [this]{ *m_cfg = VoxConfig{}; });

        root->addChild(m, 5);
    }
};

class VoxStudioPopup : public VoxSubPopup {
    EditorUI* m_editor = nullptr;
    VoxConfig* m_cfg = nullptr;
    CCDrawNode* m_preview = nullptr;
    CCLabelBMFont* m_desc = nullptr;
    CCLabelBMFont* m_meta = nullptr;
    CCLabelBMFont* m_badges = nullptr;

public:
    static VoxStudioPopup* create(EditorUI* ed, VoxConfig& cfg) {
        auto* p = new VoxStudioPopup();
        if (p && p->initWithColor({0, 0, 0, 155})) {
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
        float w = 590.f, h = 342.f;
        auto* root = createWindow(w, h, VoxLoc::studioTitle(m_cfg->lang));
        auto* menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});

        const auto& th = VoxData::getTheme(m_cfg->themeIdx);

        auto* langBtn = mkBtn(makeGDButtonSprite(VoxLoc::langLabel(m_cfg->lang), 48.f, 24.f, "GJ_button_04.png", 0.45f), [this](int) {
            m_cfg->lang = static_cast<LangId>((static_cast<int>(m_cfg->lang) + 1) % 3);
            rebuild();
        });
        langBtn->setPosition({w - 44.f, h - 25.f});
        menu->addChild(langBtn);

        auto* styleBtn = mkBtn(makeGDButtonSprite(fmt::format("STYLE: {} ({})", th.name, VoxLoc::styleShort(m_cfg->style)).c_str(), 245.f, 24.f, "GJ_button_01.png", 0.42f), [this](int) {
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
            auto* b = mkBtn(makeGDButtonSprite(VoxLoc::styleShort(styles[i]), 65.f, 22.f, active ? "GJ_button_01.png" : "GJ_button_04.png", 0.34f), [this, styles](int idx) {
                m_cfg->style = styles[idx];
                refresh();
            }, i);
            b->setPosition({w * 0.5f + (i - 3.5f) * 69.f, h - 86.f});
            menu->addChild(b);
        }

        m_desc = CCLabelBMFont::create("", "chatFont.fnt");
        m_desc->setScale(0.74f);
        m_desc->setPosition({w * 0.5f, h - 110.f});
        root->addChild(m_desc, 4);

        m_meta = CCLabelBMFont::create("", "chatFont.fnt");
        m_meta->setScale(0.62f);
        m_meta->setOpacity(215);
        m_meta->setPosition({w * 0.5f, h - 128.f});
        root->addChild(m_meta, 4);

        auto* pBg = CCScale9Sprite::create("square02_001.png");
        pBg->setColor({10, 12, 20});
        pBg->setOpacity(235);
        pBg->setContentSize({w - 52.f, 122.f});
        pBg->setPosition({w * 0.5f, 128.f});
        root->addChild(pBg, 2);

        m_preview = CCDrawNode::create();
        m_preview->setPosition({26.f, 67.f});
        root->addChild(m_preview, 4);

        m_badges = CCLabelBMFont::create("", "chatFont.fnt");
        m_badges->setScale(0.58f);
        m_badges->setPosition({w - 135.f, h - 154.f});
        root->addChild(m_badges, 6);

        auto addBottom = [&](const char* txt, float x, float bw, const char* bg, std::function<void()> fn) {
            auto* b = mkBtn(makeGDButtonSprite(txt, bw, 28.f, bg, 0.42f), [this, fn](int) { fn(); });
            b->setPosition({x, 35.f});
            menu->addChild(b);
        };
        addBottom(VoxLoc::settingsBtn(m_cfg->lang), 72.f, 88.f, "GJ_button_04.png", [this]{
            if (auto* s = StudioSettingsPopup::create(*m_cfg, [this]{ refresh(); })) addChild(s, 30);
        });
        addBottom(VoxLoc::undoVoxBtn(m_cfg->lang), 166.f, 86.f, "GJ_button_04.png", [this]{
            VoxEngine::undoTrackedVoxObjects(m_editor, 350);
            refresh();
        });
        addBottom(m_cfg->bgOn ? "BG: ON" : "BG: OFF", 252.f, 76.f, m_cfg->bgOn ? "GJ_button_01.png" : "GJ_button_04.png", [this]{
            m_cfg->bgOn = !m_cfg->bgOn;
            rebuild();
        });
        addBottom(VoxLoc::clearBtn(m_cfg->lang), 344.f, 94.f, "GJ_button_06.png", [this]{
            VoxEngine::removeSelectedObjectsSafe(m_editor);
            refresh();
        });
        addBottom(VoxLoc::decorateBtn(m_cfg->lang), 495.f, 134.f, "GJ_button_01.png", [this]{
            if (m_editor && m_cfg) VoxEngine::apply(m_editor, *m_cfg);
            removeFromParentAndCleanup(true);
        });

        root->addChild(menu, 6);
        refresh();
    }

    void refresh() {
        const auto& th = VoxData::getTheme(m_cfg->themeIdx);
        if (m_desc) {
            m_desc->setString(fmt::format("{}: {} | {}", th.name, VoxData::themeDesc(th, m_cfg->lang), VoxLoc::styleDesc(m_cfg->style, m_cfg->lang)).c_str());
        }
        if (m_meta) {
            m_meta->setString(fmt::format(
                "Style: {} | Limit: {} | Layer: {} | Glow: {:.2f}x | Tracked: {}",
                VoxLoc::styleShort(m_cfg->style), m_cfg->objectLimit, m_cfg->layer, m_cfg->glowBoost,
                VoxTracker::history().size()
            ).c_str());
        }
        if (m_badges) {
            m_badges->setString(fmt::format(
                "[{} {} {} {}]",
                m_cfg->is3D ? "3D" : "2D",
                m_cfg->enableFish ? "FISH" : "NO-FISH",
                m_cfg->enableBlackhole ? "BH" : "NO-BH",
                m_cfg->continuousBlend ? "BLEND" : "RAW"
            ).c_str());
        }

        if (!m_preview) return;
        m_preview->clear();
        m_preview->removeChildByTag(999);
        float pw = 538.f, ph = 122.f;

        ccColor4F gridCol{0.25f, 0.30f, 0.42f, 0.25f};
        for (float gx = 16.f; gx < pw - 10.f; gx += 28.f) {
            m_preview->drawSegment({gx, 8.f}, {gx, ph - 8.f}, 0.6f, gridCol);
        }
        for (float gy = 14.f; gy < ph - 8.f; gy += 24.f) {
            m_preview->drawSegment({12.f, gy}, {pw - 12.f, gy}, 0.6f, gridCol);
        }

        auto* sel = m_editor ? m_editor->getSelectedObjects() : nullptr;
        if (!sel || sel->count() == 0) {
            auto* hint = CCLabelBMFont::create(VoxLoc::previewEmpty(m_cfg->lang), "chatFont.fnt");
            hint->setScale(0.75f);
            hint->setPosition({pw * 0.5f, ph * 0.5f});
            hint->setTag(999);
            m_preview->addChild(hint);
            return;
        }

        float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
        for (auto* o : CCArrayExt<GameObject*>(sel)) {
            if (!o) continue;
            auto p = o->getPosition();
            minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
            minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
        }
        float spanX = std::max(60.f, maxX - minX + 60.f);
        float spanY = std::max(60.f, maxY - minY + 60.f);
        float scale = std::min((pw - 44.f) / spanX, (ph - 28.f) / spanY);
        float ox = (pw - spanX * scale) * 0.5f + 30.f * scale;
        float oy = (ph - spanY * scale) * 0.5f + 30.f * scale;

        ccColor4F edge{th.accent.r / 255.f, th.accent.g / 255.f, th.accent.b / 255.f, 0.98f};
        ccColor4F fill{th.primary.r / 255.f, th.primary.g / 255.f, th.primary.b / 255.f, 0.32f};
        float half = 15.f * scale;

        for (auto* o : CCArrayExt<GameObject*>(sel)) {
            if (!o) continue;
            auto p = o->getPosition();
            float cx = (p.x - minX) * scale + ox;
            float cy = (p.y - minY) * scale + oy;
            CCPoint pts[4] = {{cx - half, cy - half}, {cx + half, cy - half}, {cx + half, cy + half}, {cx - half, cy + half}};
            m_preview->drawPolygon(pts, 4, fill, 1.4f, edge);

            if (m_cfg->is3D) {
                CCPoint pts3[4] = {{cx - half + 4.f, cy - half - 4.f}, {cx + half + 4.f, cy - half - 4.f}, {cx + half + 4.f, cy + half - 4.f}, {cx - half + 4.f, cy + half - 4.f}};
                m_preview->drawPolygon(pts3, 4, {0.f, 0.f, 0.f, 0.1f}, 0.8f, {th.secondary.r / 255.f, th.secondary.g / 255.f, th.secondary.b / 255.f, 0.7f});
            }
        }

        if (m_cfg->style == DecoStyle::Blackhole && m_cfg->enableBlackhole) {
            m_preview->drawCircle({pw * 0.5f, ph * 0.65f}, 18.f, edge, 1.5f, {0.06f, 0.05f, 0.09f, 0.95f}, 24);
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

        auto* card = CCScale9Sprite::create("square02_001.png");
        card->setColor({22, 16, 36});
        card->setOpacity(235);
        card->setContentSize({44.f, 44.f});

        auto* v = CCLabelBMFont::create("V", "bigFont.fnt");
        v->setColor({255, 88, 200});
        v->setScale(0.85f);
        v->setPosition({22.f, 22.f});
        card->addChild(v, 2);
        m_btn = card;

        float savedX = Mod::get()->getSavedValue<float>("vox_btn_x", win.width * 0.5f + 120.f);
        float savedY = Mod::get()->getSavedValue<float>("vox_btn_y", win.height - 54.f);
        m_btn->setPosition({
            std::clamp(savedX, 32.f, win.width - 32.f),
            std::clamp(savedY, 32.f, win.height - 32.f)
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
        if ((dx * dx + dy * dy) <= (32.f * 32.f)) {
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
            float nx = std::clamp(m_btnStart.x + dx, 32.f, win.width - 32.f);
            float ny = std::clamp(m_btnStart.y + dy, 32.f, win.height - 32.f);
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
