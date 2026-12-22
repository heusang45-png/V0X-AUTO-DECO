#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/utils/cocos.hpp>
#include <string>

using namespace geode::prelude;

enum class DecoStyle {
    FlatBlue = 0,
    FlatViolet = 1,
    FlatRose = 2,
    FlatDark = 3
};

static void setChannelColor(LevelEditorLayer* editorLayer, int channelID, ccColor3B color, bool blending) {
    if (!editorLayer || !editorLayer->m_levelSettings || !editorLayer->m_levelSettings->m_effectManager) return;
    if (auto action = editorLayer->m_levelSettings->m_effectManager->getColorAction(channelID)) {
        action->m_fromColor = color;
        action->m_toColor = color;
        action->m_blending = blending;
    }
}

static std::string makeFlatBlock(float x, float y, float rot, float scale, int colChannel) {
    // 211 = blok polos solid tanpa garis tepi & tanpa hitbox
    // Skala 1.03x biar blok bersebelahan nyatu rapi tanpa celah garis putih
    // zLayer 3 (B1) zOrder 10 = di depan blok layout default, tapi di belakang player/portal/orb
    return fmt::format(
        "1,211,2,{:.2f},3,{:.2f},6,{:.1f},20,1,21,{},24,3,25,10,32,{:.3f},57,99;",
        x, y, rot, colChannel, scale * 1.03f
    );
}

static std::string buildAutoDecoString(CCArray* selectedObjs, DecoStyle style, LevelEditorLayer* editorLayer, bool applyColors, int& solidCount) {
    solidCount = 0;

    if (applyColors && editorLayer) {
        ccColor3B bg = {74, 154, 184};
        ccColor3B block = {26, 108, 194};
        ccColor3B ground = {22, 68, 165};

        switch (style) {
            case DecoStyle::FlatBlue:
                bg = {74, 154, 184};     // Biru langit lembut (BG)
                block = {26, 108, 194};  // Biru flat solid (Blok & Obj)
                ground = {22, 68, 165};  // Biru tua solid (Ground & Line)
                break;
            case DecoStyle::FlatViolet:
                bg = {118, 92, 168};
                block = {78, 52, 138};
                ground = {52, 30, 98};
                break;
            case DecoStyle::FlatRose:
                bg = {186, 104, 128};
                block = {148, 58, 86};
                ground = {106, 36, 58};
                break;
            case DecoStyle::FlatDark:
                bg = {46, 52, 64};
                block = {28, 32, 42};
                ground = {18, 21, 28};
                break;
        }

        setChannelColor(editorLayer, 1, block, false);     // Col 1: Blok flat
        setChannelColor(editorLayer, 1000, bg, false);     // BG
        setChannelColor(editorLayer, 1001, ground, false); // Ground 1
        setChannelColor(editorLayer, 1002, ground, false); // Garis Ground
        setChannelColor(editorLayer, 1004, block, false);  // Outline / Obj default
        setChannelColor(editorLayer, 1009, ground, false); // Ground 2
    }

    std::string result;
    for (auto* obj : CCArrayExt<GameObject*>(selectedObjs)) {
        if (!obj) continue;
        // Lewati Start Pos, spike, portal, orb, pad, trigger, dan deco yang sudah ada
        if (obj->m_objectID == 31) continue;
        if (obj->m_objectType != GameObjectType::Solid) continue;

        CCPoint pos = obj->getPosition();
        float s = obj->getScale();
        float r = obj->getRotation();

        result += makeFlatBlock(pos.x, pos.y, r, s, 1);
        ++solidCount;
    }
    return result;
}

class AutoDecoPopup : public geode::Popup {
protected:
    EditorUI* m_editorUI = nullptr;
    DecoStyle m_style = DecoStyle::FlatBlue;
    bool m_autoColor = true;
    CCLabelBMFont* m_statusLabel = nullptr;
    CCLabelBMFont* m_colorBtnLabel = nullptr;

    bool init(EditorUI* editorUI) {
        if (!Popup::init(380.f, 235.f)) return false;
        m_editorUI = editorUI;
        this->setTitle("Vox Auto Deco v2 (Flat)");

        auto winSize = m_mainLayer->getContentSize();

        m_statusLabel = CCLabelBMFont::create("Style: Flat Blue (Polos + Bersih)", "goldFont.fnt");
        m_statusLabel->setScale(0.62f);
        m_statusLabel->setPosition({winSize.width / 2.f, winSize.height - 52.f});
        m_mainLayer->addChild(m_statusLabel);

        auto styleMenu = CCMenu::create();
        styleMenu->setPosition({winSize.width / 2.f, winSize.height / 2.f + 12.f});
        m_mainLayer->addChild(styleMenu);

        const char* names[4] = {"Blue", "Violet", "Rose", "Dark"};
        float startX = -126.f;
        for (int i = 0; i < 4; ++i) {
            auto spr = ButtonSprite::create(names[i]);
            spr->setScale(0.72f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AutoDecoPopup::onSelectStyle));
            btn->setTag(i);
            btn->setPosition({startX + (i * 84.f), 18.f});
            styleMenu->addChild(btn);
        }

        auto colSpr = ButtonSprite::create("Auto BG/Warna: ON");
        colSpr->setScale(0.62f);
        m_colorBtnLabel = colSpr->m_label;
        auto colBtn = CCMenuItemSpriteExtra::create(colSpr, this, menu_selector(AutoDecoPopup::onToggleColor));
        colBtn->setPosition({0.f, -26.f});
        styleMenu->addChild(colBtn);

        auto info = CCLabelBMFont::create("Flat Lineless | Blok Solid Saja | Layer 1 | Group 99", "chatFont.fnt");
        info->setScale(0.62f);
        info->setColor({210, 230, 255});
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
            "Style: Flat Blue (Polos + Bersih)",
            "Style: Flat Violet (Ungu Minimalis)",
            "Style: Flat Rose (Pink Kalem Flat)",
            "Style: Flat Dark (Abu Gelap Bersih)"
        };
        if (m_statusLabel && tag >= 0 && tag < 4) {
            m_statusLabel->setString(labels[tag]);
        }
    }

    void onToggleColor(CCObject*) {
        m_autoColor = !m_autoColor;
        if (m_colorBtnLabel) {
            m_colorBtnLabel->setString(m_autoColor ? "Auto BG/Warna: ON" : "Auto BG/Warna: OFF");
        }
    }

    void onApplyDeco(CCObject*) {
        if (!m_editorUI || !m_editorUI->m_editorLayer) return;

        auto selected = m_editorUI->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Auto Deco", "Seleksi dulu blok layout yang mau didekorasi di editor!", "OK")->show();
            return;
        }

        int solidCount = 0;
        std::string decoStr = buildAutoDecoString(selected, m_style, m_editorUI->m_editorLayer, m_autoColor, solidCount);

        if (!decoStr.empty()) {
            m_editorUI->deselectAll();
            m_editorUI->pasteObjects(decoStr, false, false);
            Notification::create(
                fmt::format("Berhasil! {} blok flat dibuat (Play test bentar kalau warna belum ganti)", solidCount),
                NotificationIcon::Success
            )->show();
        } else if (m_autoColor) {
            Notification::create(
                "Warna BG & Ground diupdate! (Tidak ada blok solid terpilih)",
                NotificationIcon::Info
            )->show();
        } else {
            FLAlertLayer::create("Auto Deco", "Yang dipilih bukan blok solid (spike/portal dilewati biar rapi).", "OK")->show();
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
