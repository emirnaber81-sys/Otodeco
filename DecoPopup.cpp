#include "DecoPopup.hpp"
#include "AIClient.hpp"
#include "Analyzer.hpp"
#include "EditorBridge.hpp"
#include "Generator.hpp"
#include "Prompt.hpp"
#include "Strings.hpp"
#include "Style.hpp"

using namespace geode::prelude;

namespace autodeco {

namespace {
struct PresetDef { char const* key; char const* promptTr; char const* promptEn; };
constexpr PresetDef kPresets[] = {
    {"p_hell",   "cehennem temali guzel volkanik arka planli bir level", "hell themed level with a beautiful volcanic background"},
    {"p_ice",    "buzlu karli donmus bir dunya, mavi isiklar",           "frozen icy snow world with blue glowing lights"},
    {"p_forest", "gizemli karanlik bir orman, yesil isiltilar",          "mysterious dark forest with green glows"},
    {"p_neon",   "neon siberpunk sehir, pembe ve mavi isiklar",          "neon cyberpunk city with pink and cyan lights"},
    {"p_space",  "derin uzay, yildizlar ve mor galaksi",                 "deep space with stars and a purple galaxy"},
    {"p_desert", "gun batiminda sicak bir col",                          "hot desert at sunset"},
    {"p_ocean",  "derin deniz alti, biyolumines isiklar",                "deep ocean with bioluminescent lights"},
};

ButtonSprite* makeBtn(char const* text, int width, float height, float scale, char const* tex) {
    return ButtonSprite::create(text, width, true, "bigFont.fnt", tex, height, scale);
}
} // namespace

void DecoPopup::open(LevelEditorLayer* editor) {
    if (!editor) return;
    auto popup = new DecoPopup();
    if (popup->init(editor)) {
        popup->autorelease();
        popup->show();
    } else {
        delete popup;
    }
}

DecoPopup::~DecoPopup() {
    if (m_editor) m_editor->release();
}

bool DecoPopup::init(LevelEditorLayer* editor) {
    if (!Popup::init(400.f, 290.f)) return false;
    m_editor = editor;
    m_editor->retain();

    this->setTitle(tr("title"));

    auto cs = m_mainLayer->getContentSize();
    float cx = cs.width / 2, cy = cs.height / 2;

    m_stats = CCLabelBMFont::create("-", "chatFont.fnt");
    m_stats->setScale(0.8f);
    m_stats->setPosition({cx, cy + 105.f});
    m_mainLayer->addChild(m_stats);

    auto label = CCLabelBMFont::create(tr("prompt_label").c_str(), "bigFont.fnt");
    label->setScale(0.4f);
    label->setPosition({cx, cy + 84.f});
    m_mainLayer->addChild(label);

    m_input = TextInput::create(340.f, tr("prompt_hint"), "chatFont.fnt");
    m_input->setMaxCharCount(240);
    m_input->setPosition({cx, cy + 60.f});
    m_mainLayer->addChild(m_input);

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(menu);

    // preset buttons: 2 rows x 4
    int i = 0;
    for (auto const& p : kPresets) {
        auto btn = CCMenuItemSpriteExtra::create(
            makeBtn(tr(p.key).c_str(), 74, 22.f, 0.45f, "GJ_button_04.png"), this,
            menu_selector(DecoPopup::onPreset));
        btn->setTag(i);
        int col = i % 4, row = i / 4;
        btn->setPosition({cx - 117.f + col * 78.f, cy + 28.f - row * 26.f});
        menu->addChild(btn);
        ++i;
    }

    // toggles
    auto mod = Mod::get();
    m_hideToggle = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(DecoPopup::onToggleHide), 0.55f);
    m_hideToggle->toggle(mod->getSettingValue<bool>("hide-originals"));
    m_hideToggle->setPosition({cx - 150.f, cy - 26.f});
    menu->addChild(m_hideToggle);
    auto hideLbl = CCLabelBMFont::create(tr("hide_toggle").c_str(), "bigFont.fnt");
    hideLbl->setScale(0.32f);
    hideLbl->setAnchorPoint({0.f, 0.5f});
    hideLbl->setPosition({cx - 134.f, cy - 26.f});
    m_mainLayer->addChild(hideLbl);

    m_glowToggle = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(DecoPopup::onToggleGlow), 0.55f);
    m_glowToggle->toggle(mod->getSettingValue<bool>("use-glow"));
    m_glowToggle->setPosition({cx - 150.f, cy - 48.f});
    menu->addChild(m_glowToggle);
    auto glowLbl = CCLabelBMFont::create(tr("glow_toggle").c_str(), "bigFont.fnt");
    glowLbl->setScale(0.32f);
    glowLbl->setAnchorPoint({0.f, 0.5f});
    glowLbl->setPosition({cx - 134.f, cy - 48.f});
    m_mainLayer->addChild(glowLbl);

    // action buttons
    auto gen = CCMenuItemSpriteExtra::create(
        makeBtn(tr("generate").c_str(), 170, 30.f, 0.6f, "GJ_button_01.png"), this, menu_selector(DecoPopup::onGenerate));
    gen->setPosition({cx, cy - 78.f});
    menu->addChild(gen);

    auto clr = CCMenuItemSpriteExtra::create(
        makeBtn(tr("clear").c_str(), 120, 24.f, 0.5f, "GJ_button_06.png"), this, menu_selector(DecoPopup::onClear));
    clr->setPosition({cx - 90.f, cy - 108.f});
    menu->addChild(clr);

    auto unh = CCMenuItemSpriteExtra::create(
        makeBtn(tr("unhide").c_str(), 150, 24.f, 0.5f, "GJ_button_04.png"), this, menu_selector(DecoPopup::onUnhide));
    unh->setPosition({cx + 85.f, cy - 108.f});
    menu->addChild(unh);

    // status + spinner
    m_status = CCLabelBMFont::create("", "chatFont.fnt");
    m_status->setScale(0.7f);
    m_status->setPosition({cx, cy - 132.f});
    m_mainLayer->addChild(m_status);

    m_spinner = LoadingSpinner::create(20.f);
    m_spinner->setPosition({cx + 170.f, cy - 132.f});
    m_spinner->setVisible(false);
    m_mainLayer->addChild(m_spinner);

    setStatus(tr("ready"));
    auto col = collectFromEditor(m_editor, optionsFromSettings().editorLayer);
    refreshStats(analyze(std::move(col.raw)));
    return true;
}

void DecoPopup::setStatus(std::string const& text, bool error) {
    m_status->setString(text.c_str());
    m_status->setColor(error ? ccColor3B{255, 110, 110} : ccColor3B{255, 255, 255});
    m_status->limitLabelWidth(340.f, 0.7f, 0.25f);
}

void DecoPopup::setBusy(bool busy) {
    m_busy = busy;
    m_spinner->setVisible(busy);
}

void DecoPopup::refreshStats(Analysis const& a) {
    if (a.empty()) { m_stats->setString(tr("no_objects").c_str()); return; }
    int len = static_cast<int>((a.maxX - a.minX) / kCell) + 1;
    int hei = static_cast<int>((a.maxY - a.minY) / kCell) + 1;
    std::string s = "Blocks " + std::to_string(a.blocks) + "  Slopes " + std::to_string(a.slopes) +
                    "  Spikes " + std::to_string(a.hazards) + "  Size " + std::to_string(len) + "x" + std::to_string(hei);
    m_stats->setString(s.c_str());
    m_stats->limitLabelWidth(360.f, 0.8f, 0.3f);
}

void DecoPopup::onToggleHide(CCObject*) {
    // callback runs before the toggler flips, so the new value is the inverse
    Mod::get()->setSettingValue<bool>("hide-originals", !m_hideToggle->isToggled());
}
void DecoPopup::onToggleGlow(CCObject*) {
    Mod::get()->setSettingValue<bool>("use-glow", !m_glowToggle->isToggled());
}

void DecoPopup::onPreset(CCObject* sender) {
    int idx = static_cast<CCNode*>(sender)->getTag();
    if (idx < 0 || idx >= static_cast<int>(std::size(kPresets))) return;
    bool en = Mod::get()->getSettingValue<std::string>("language") == "en";
    m_input->setString(en ? kPresets[idx].promptEn : kPresets[idx].promptTr);
}

void DecoPopup::onClear(CCObject*) {
    int n = removeGenerated(m_editor, optionsFromSettings().editorLayer);
    setStatus(tr("cleared") + std::to_string(n));
}

void DecoPopup::onUnhide(CCObject*) {
    int n = unhideOriginals(m_editor, optionsFromSettings().editorLayer);
    setStatus(tr("unhidden") + std::to_string(n));
}

void DecoPopup::onGenerate(CCObject*) {
    if (m_busy) { setStatus(tr("busy")); return; }

    std::string wish = m_input->getString();
    wish.erase(0, wish.find_first_not_of(" \t\r\n"));
    wish.erase(wish.find_last_not_of(" \t\r\n") + 1);
    if (wish.empty()) { setStatus(tr("empty_prompt"), true); return; }

    auto opt = optionsFromSettings();
    auto col = collectFromEditor(m_editor, opt.editorLayer);
    auto analysis = analyze(std::move(col.raw));
    refreshStats(analysis);
    if (analysis.empty()) { setStatus(tr("no_objects"), true); return; }

    auto mod = Mod::get();
    std::string key = mod->getSettingValue<std::string>("api-key");
    std::string url = mod->getSettingValue<std::string>("api-url");
    std::string model = mod->getSettingValue<std::string>("model");

    Style offline = presetFromPrompt(wish);
    if (key.empty() || url.empty()) {
        applyStyle(offline, tr("offline"));
        return;
    }

    auto summary = summarizeForAI(analysis, 600);
    auto body = buildRequestBody(model, buildSystemPrompt(opt.allowedExtraIds), buildUserPrompt(summary, wish));

    setBusy(true);
    setStatus(tr("asking_ai"));
    WeakRef<DecoPopup> self = this;
    postJsonAsync(url, key, body, [self, offline](int code, std::string text) {
        auto layer = self.lock();
        if (!layer) return; // window was closed
        layer->setBusy(false);

        auto resp = parseChatResponse(text);
        if (code < 200 || code >= 300 || !resp.ok) {
            std::string why = !resp.error.empty() ? resp.error : ("HTTP " + std::to_string(code));
            layer->applyStyle(offline, tr("ai_failed") + why);
            return;
        }
        auto style = parseStyleFromAI(resp.content, offline);
        if (!style) {
            layer->applyStyle(offline, tr("ai_bad_json"));
            return;
        }
        layer->applyStyle(*style, style->theme);
    });
}

void DecoPopup::applyStyle(Style const& style, std::string const& note) {
    auto opt = optionsFromSettings();
    auto col = collectFromEditor(m_editor, opt.editorLayer); // fresh handles right before applying
    auto analysis = analyze(col.raw);
    if (analysis.empty()) { setStatus(tr("no_objects"), true); return; }

    auto gen = generate(analysis, style, opt);
    applyToEditor(m_editor, col, gen);
    refreshStats(analysis);
    setStatus(tr("applied") + "  [" + note + "]  " + gen.report());
}

} // namespace autodeco
