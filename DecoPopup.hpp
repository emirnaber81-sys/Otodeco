#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/LoadingSpinner.hpp>
#include "Types.hpp"

namespace autodeco {

/// "AI Auto Decoration" window (popup), opened from the editor pause menu.
class DecoPopup : public geode::Popup {
public:
    static void open(LevelEditorLayer* editor);

protected:
    bool init(LevelEditorLayer* editor);
    ~DecoPopup();

    void onGenerate(cocos2d::CCObject*);
    void onClear(cocos2d::CCObject*);
    void onUnhide(cocos2d::CCObject*);
    void onPreset(cocos2d::CCObject*);
    void onToggleHide(cocos2d::CCObject*);
    void onToggleGlow(cocos2d::CCObject*);

    void setStatus(std::string const& text, bool error = false);
    void setBusy(bool busy);
    void refreshStats(Analysis const& a);
    void applyStyle(Style const& style, std::string const& note);

    LevelEditorLayer* m_editor = nullptr;
    geode::TextInput* m_input = nullptr;
    cocos2d::CCLabelBMFont* m_stats = nullptr;
    cocos2d::CCLabelBMFont* m_status = nullptr;
    geode::LoadingSpinner* m_spinner = nullptr;
    CCMenuItemToggler* m_hideToggle = nullptr;
    CCMenuItemToggler* m_glowToggle = nullptr;
    bool m_busy = false;
};

} // namespace autodeco
