#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/utils/cocos.hpp>
#include <vector>
#include <string>

using namespace geode::prelude;

enum class DecoStyle {
    VoidBlackhole = 0,
    CosmicNeon = 1,
    AnathemaDark = 2,
    CleanModern = 3
};

static void setChannelColor(LevelEditorLayer* editorLayer, int channelID, ccColor3B color, bool blending) {
    if (!editorLayer || !editorLayer->m_levelSettings || !editorLayer->m_levelSettings->m_effectManager) return;
    if (auto action = editorLayer->m_levelSettings->m_effectManager->getColorAction(channelID)) {
        action->m_fromColor = color;
        action->m_toColor = color;
        action->m_blending = blending;
    }
}

static std::string makeObj(int id, float x, float y, float rot, float scale, int zLayer, int zOrder, int col1, int col2 = 0) {
    std::string s = fmt::format(
        "1,{},2,{:.2f},3,{:.2f},6,{:.1f},20,1,21,{},24,{},25,{},32,{:.3f},57,99",
        id, x, y, rot, col1, zLayer, zOrder, scale
    );
    if (col2 > 0) {
        s += fmt::format(",22,{}", col2);
    }
    s += ";";
    return s;
}

static std::string buildAutoDecoString(CCArray* selectedObjs, DecoStyle style, LevelEditorLayer* editorLayer, bool applyColors) {
    if (applyColors && editorLayer) {
        switch (style) {
            case DecoStyle::VoidBlackhole:
                setChannelColor(editorLayer, 1, {140, 45, 255}, true);
                setChannelColor(editorLayer, 2, {205, 130, 255}, false);
                setChannelColor(editorLayer, 3, {45, 10, 90}, false);
                break;
            case DecoStyle::CosmicNeon:
                setChannelColor(editorLayer, 1, {0, 235, 255}, true);
                setChannelColor(editorLayer, 2, {175, 60, 255}, true);
                setChannelColor(editorLayer, 3, {235, 245, 255}, false);
                break;
            case DecoStyle::AnathemaDark:
                setChannelColor(editorLayer, 1, {185, 25, 55}, true);
                setChannelColor(editorLayer, 2, {110, 15, 35}, false);
                setChannelColor(editorLayer, 3, {40, 8, 16}, false);
                break;
            case DecoStyle::CleanModern:
                setChannelColor(editorLayer, 1, {210, 230, 255}, true);
                setChannelColor(editorLayer, 2, {120, 185, 255}, false);
                setChannelColor(editorLayer, 3, {30, 34, 42}, false);
                break;
        }
    }

    std::string result;
    for (auto* obj : CCArrayExt<GameObject*>(selectedObjs)) {
        if (!obj) continue;
        if (obj->m_objectID == 31) continue;

        CCPoint pos = obj->getPosition();
        float s = obj->getScale();
        float r = obj->getRotation();
        float offset = 14.5f * s;

        switch (style) {
            case DecoStyle::VoidBlackhole: {
                result += makeObj(211, pos.x, pos.y, r, s, 1, 1, 1010);
                result += makeObj(503, pos.x, pos.y, r, s * 1.40f, -1, -2, 1010);
                result += makeObj(504, pos.x, pos.y + (6.0f * s), r, s * 0.95f, 3, 4, 1);
                result += makeObj(504, pos.x, pos.y - (6.0f * s), r + 180.f, s * 0.95f, 3, 4, 1);
                result += makeObj(917, pos.x, pos.y + offset, r, s, 5, 7, 2);
                result += makeObj(917, pos.x, pos.y - offset, r, s, 5, 7, 2);
                result += makeObj(917, pos.x - offset, pos.y, r + 90.f, s, 5, 7, 2);
                result += makeObj(917, pos.x + offset, pos.y, r + 90.f, s, 5, 7, 2);
                break;
            }
            case DecoStyle::CosmicNeon: {
                result += makeObj(211, pos.x, pos.y, r, s, 1, 1, 1010);
                result += makeObj(504, pos.x, pos.y + (5.0f * s), r, s, 3, 3, 1);
                result += makeObj(504, pos.x, pos.y - (5.0f * s), r + 180.f, s, 3, 3, 2);
                result += makeObj(505, pos.x - (7.f * s), pos.y + (7.f * s), r, s * 0.6f, 5, 5, 1);
                result += makeObj(505, pos.x + (7.f * s), pos.y - (7.f * s), r + 180.f, s * 0.6f, 5, 5, 2);
                result += makeObj(917, pos.x, pos.y + offset, r, s, 5, 8, 1004);
                result += makeObj(917, pos.x, pos.y - offset, r, s, 5, 8, 1004);
                result += makeObj(917, pos.x - offset, pos.y, r + 90.f, s, 5, 8, 1004);
                result += makeObj(917, pos.x + offset, pos.y, r + 90.f, s, 5, 8, 1004);
                break;
            }
            case DecoStyle::AnathemaDark: {
                result += makeObj(211, pos.x, pos.y, r, s, 1, 1, 1010);
                result += makeObj(503, pos.x, pos.y, r, s * 1.65f, -1, -3, 1010);
                result += makeObj(503, pos.x, pos.y, r, s * 0.75f, 3, 2, 1);
                result += makeObj(917, pos.x, pos.y + offset, r, s, 5, 6, 2);
                result += makeObj(917, pos.x, pos.y - offset, r, s, 5, 6, 2);
                result += makeObj(917, pos.x - offset, pos.y, r + 90.f, s, 5, 6, 2);
                result += makeObj(917, pos.x + offset, pos.y, r + 90.f, s, 5, 6, 2);
                break;
            }
            case DecoStyle::CleanModern: {
                result += makeObj(211, pos.x, pos.y, r, s, 1, 1, 3);
                result += makeObj(503, pos.x, pos.y, r, s * 1.15f, -1, -1, 1);
                result += makeObj(917, pos.x, pos.y + offset, r, s, 5, 7, 1004);
                result += makeObj(917, pos.x, pos.y - offset, r, s, 5, 7, 1004);
                result += makeObj(917, pos.x - offset, pos.y, r + 90.f, s, 5, 7, 1004);
                result += makeObj(917, pos.x + offset, pos.y, r + 90.f, s, 5, 7, 1004);
                result += makeObj(917, pos.x, pos.y, r, s * 0.55f, 5, 8, 2);
                break;
            }
        }
    }
    return result;
}

class AutoDecoPopup : public geode::Popup {
protected:
    EditorUI* m_editorUI = nullptr;
    DecoStyle m_style = DecoStyle::VoidBlackhole;
    bool m_autoColor = true;
    CCLabelBMFont* m_statusLabel = nullptr;
    CCLabelBMFont* m_colorBtnLabel = nullptr;

    bool init(EditorUI* editorUI) {
        if (!Popup::init(380.f, 235.f)) return false;
        m_editorUI = editorUI;
        this->setTitle("Vox Auto Deco (Free)");

        auto winSize = m_mainLayer->getContentSize();

        m_statusLabel = CCLabelBMFont::create("Style: Void / Blackhole", "goldFont.fnt");
        m_statusLabel->setScale(0.65f);
        m_statusLabel->setPosition({winSize.width / 2.f, winSize.height - 52.f});
        m_mainLayer->addChild(m_statusLabel);

        auto styleMenu = CCMenu::create();
        styleMenu->setPosition({winSize.width / 2.f, winSize.height / 2.f + 12.f});
        m_mainLayer->addChild(styleMenu);

        const char* names[4] = {"Void", "Cosmic", "Anathema", "Modern"};
        float startX = -126.f;
        for (int i = 0; i < 4; ++i) {
            auto spr = ButtonSprite::create(names[i]);
            spr->setScale(0.72f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AutoDecoPopup::onSelectStyle));
            btn->setTag(i);
            btn->setPosition({startX + (i * 84.f), 18.f});
            styleMenu->addChild(btn);
        }

        auto colSpr = ButtonSprite::create("Auto Warna: ON");
        colSpr->setScale(0.65f);
        m_colorBtnLabel = colSpr->m_label;
        auto colBtn = CCMenuItemSpriteExtra::create(colSpr, this, menu_selector(AutoDecoPopup::onToggleColor));
        colBtn->setPosition({0.f, -26.f});
        styleMenu->addChild(colBtn);

        auto info = CCLabelBMFont::create("Layer 1 | Group 99 | Zero Hitbox | Support Undo", "chatFont.fnt");
        info->setScale(0.65f);
        info->setColor({200, 200, 220});
        info->setPosition({winSize.width / 2.f, 54.f});
        m_mainLayer->addChild(info);

        auto applyMenu = CCMenu::create();
        applyMenu->setPosition({winSize.width / 2.f, 28.f});
        m_mainLayer->addChild(applyMenu);

        auto applySpr = ButtonSprite::create("DECORATE SEKARANG");
        applySpr->setScale(0.82f);
        auto applyBtn = CCMenuItemSpriteExtra::create(applySpr, this, menu_selector(AutoDecoPopup::onApplyDeco));
        applyMenu->addChild(applyBtn);

        return true;
    }

    void onSelectStyle(CCObject* sender) {
        int tag = sender->getTag();
        m_style = static_cast<DecoStyle>(tag);
        const char* labels[4] = {
            "Style: Void / Blackhole (Dark + Violet)",
            "Style: Cosmic Neon (Cyan + Purple)",
            "Style: Anathema Dark (3D Shadow + Crimson)",
            "Style: Clean Modern (Minimalist Sleek)"
        };
        if (m_statusLabel && tag >= 0 && tag < 4) {
            m_statusLabel->setString(labels[tag]);
        }
    }

    void onToggleColor(CCObject*) {
        m_autoColor = !m_autoColor;
        if (m_colorBtnLabel) {
            m_colorBtnLabel->setString(m_autoColor ? "Auto Warna: ON" : "Auto Warna: OFF");
        }
    }

    void onApplyDeco(CCObject*) {
        if (!m_editorUI || !m_editorUI->m_editorLayer) return;

        auto selected = m_editorUI->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Auto Deco", "Seleksi dulu blok layout yang mau didekorasi di editor!", "OK")->show();
            return;
        }

        unsigned int count = selected->count();
        std::string decoStr = buildAutoDecoString(selected, m_style, m_editorUI->m_editorLayer, m_autoColor);

        if (!decoStr.empty()) {
            m_editorUI->deselectAll();
            m_editorUI->pasteObjects(decoStr, false, false);
            Notification::create(
                fmt::format("Berhasil dekorasi {} blok!", count),
                NotificationIcon::Success
            )->show();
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
            auto spr = ButtonSprite::create("Deco");
            spr->setScale(0.65f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr,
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
