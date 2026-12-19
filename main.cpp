#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include "AutoDecoLayer.hpp"

using namespace geode::prelude;

class $modify(AutoDecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto win = CCDirector::sharedDirector()->getWinSize();
        auto mod = Mod::get();

        auto menu = CCMenu::create();
        menu->setID("auto-deco-menu"_spr);
        menu->setPosition({0.f, 0.f});

        auto spr = ButtonSprite::create("AI Deco", "goldFont.fnt", "GJ_button_04.png", 0.6f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AutoDecoEditorUI::onAutoDeco));
        btn->setID("auto-deco-button"_spr);
        // offsets are measured from the top-right corner (see mod settings)
        float ox = static_cast<float>(mod->getSettingValue<int64_t>("button-offset-x"));
        float oy = static_cast<float>(mod->getSettingValue<int64_t>("button-offset-y"));
        btn->setPosition({win.width - ox, win.height - oy});
        menu->addChild(btn);

        this->addChild(menu, 100);
        return true;
    }

    void onAutoDeco(CCObject*) {
        autodeco::AutoDecoLayer::open(m_editorLayer);
    }
};
