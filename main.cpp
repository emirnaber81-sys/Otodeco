#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include "DecoPopup.hpp"

using namespace geode::prelude;

// The only hook: adds an "AI Deco" button to the editor's pause menu.
// No settings are read here, so nothing can fail while the editor is loading.
class $modify(AutoDecoPause, EditorPauseLayer) {
    void customSetup() {
        EditorPauseLayer::customSetup();

        auto menu = CCMenu::create();
        menu->setID("auto-deco-menu"_spr);
        menu->setPosition({0.f, 0.f});

        auto spr = ButtonSprite::create("AI Deco", "goldFont.fnt", "GJ_button_04.png", 0.6f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AutoDecoPause::onAutoDeco));
        btn->setID("auto-deco-button"_spr);
        btn->setPosition({70.f, 40.f});
        menu->addChild(btn);

        this->addChild(menu, 10);
    }

    void onAutoDeco(CCObject*) {
        if (m_editorLayer) autodeco::DecoPopup::open(m_editorLayer);
    }
};
