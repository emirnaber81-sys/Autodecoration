#include "AutoDecoLayer.hpp"
#include "AIClient.hpp"
#include "Strings.hpp"
#include "Analyzer.hpp"
#include "Generator.hpp"
#include "Prompt.hpp"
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

ButtonSprite* makeBtn(char const* text, int width, float height = 30.f, float scale = 0.6f,
                      char const* tex = "GJ_button_01.png") {
    return ButtonSprite::create(text, width, true, "bigFont.fnt", tex, height, scale);
}
} // namespace

// ------------------------------------------------------------------ lifecycle
void AutoDecoLayer::open(LevelEditorLayer* editor) {
    auto layer = AutoDecoLayer::create(editor);
    if (!layer) return;
    auto scene = CCScene::create();
    scene->addChild(layer);
    CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.4f, scene));
}

AutoDecoLayer* AutoDecoLayer::create(LevelEditorLayer* editor) {
    auto ret = new AutoDecoLayer();
    if (ret->init(editor)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

AutoDecoLayer::~AutoDecoLayer() {
    if (m_editor) m_editor->release();
}

bool AutoDecoLayer::init(LevelEditorLayer* editor) {
    if (!CCLayer::init()) return false;
    m_editor = editor;
    m_editor->retain();

    auto win = CCDirector::sharedDirector()->getWinSize();
    setKeypadEnabled(true);

    // background
    auto bg = CCLayerGradient::create(ccc4(20, 10, 34, 255), ccc4(46, 16, 18, 255));
    addChild(bg, -10);

    auto title = CCLabelBMFont::create(tr("title").c_str(), "goldFont.fnt");
    title->setScale(0.9f);
    title->setPosition({win.width / 2, win.height - 24.f});
    addChild(title);

    // ---------------------------------------------------------- left: analysis panel
    auto panel = CCScale9Sprite::create("square02_001.png", {0, 0, 80, 80});
    panel->setContentSize({220, 170});
    panel->setOpacity(110);
    panel->setPosition({win.width * 0.22f, win.height * 0.57f});
    addChild(panel);

    auto panelTitle = CCLabelBMFont::create(tr("stats_title").c_str(), "goldFont.fnt");
    panelTitle->setScale(0.6f);
    panelTitle->setPosition({panel->getPositionX(), panel->getPositionY() + 70.f});
    addChild(panelTitle);

    m_stats = CCLabelBMFont::create("-", "chatFont.fnt");
    m_stats->setScale(0.85f);
    m_stats->setAlignment(kCCTextAlignmentLeft);
    m_stats->setAnchorPoint({0.f, 1.f});
    m_stats->setPosition({panel->getPositionX() - 95.f, panel->getPositionY() + 52.f});
    addChild(m_stats);

    // ---------------------------------------------------------- right: prompt + presets
    float rx = win.width * 0.67f;
    auto label = CCLabelBMFont::create(tr("prompt_label").c_str(), "bigFont.fnt");
    label->setScale(0.42f);
    label->setPosition({rx, win.height - 58.f});
    addChild(label);

    m_input = TextInput::create(300.f, tr("prompt_hint"), "chatFont.fnt");
    m_input->setMaxCharCount(240);
    m_input->setPosition({rx, win.height - 84.f});
    addChild(m_input);

    auto presetMenu = CCMenu::create();
    presetMenu->setPosition({0, 0});
    addChild(presetMenu);
    int i = 0;
    bool en = Mod::get()->getSettingValue<std::string>("language") == "en";
    for (auto const& p : kPresets) {
        auto spr = makeBtn(tr(p.key).c_str(), 66, 24.f, 0.5f, "GJ_button_04.png");
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AutoDecoLayer::onPreset));
        btn->setTag(i);
        (void)en;
        int col = i % 4, row = i / 4;
        btn->setPosition({rx - 114.f + col * 76.f, win.height - 120.f - row * 30.f});
        presetMenu->addChild(btn);
        ++i;
    }

    // toggles
    auto toggleMenu = CCMenu::create();
    toggleMenu->setPosition({0, 0});
    addChild(toggleMenu);

    m_hideToggle = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(AutoDecoLayer::onToggleHide), 0.6f);
    m_hideToggle->toggle(Mod::get()->getSettingValue<bool>("hide-originals"));
    m_hideToggle->setPosition({rx - 130.f, win.height - 190.f});
    toggleMenu->addChild(m_hideToggle);
    auto hideLbl = CCLabelBMFont::create(tr("hide_toggle").c_str(), "bigFont.fnt");
    hideLbl->setScale(0.35f);
    hideLbl->setAnchorPoint({0.f, 0.5f});
    hideLbl->setPosition({rx - 114.f, win.height - 190.f});
    addChild(hideLbl);

    m_glowToggle = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(AutoDecoLayer::onToggleGlow), 0.6f);
    m_glowToggle->toggle(Mod::get()->getSettingValue<bool>("use-glow"));
    m_glowToggle->setPosition({rx - 130.f, win.height - 216.f});
    toggleMenu->addChild(m_glowToggle);
    auto glowLbl = CCLabelBMFont::create(tr("glow_toggle").c_str(), "bigFont.fnt");
    glowLbl->setScale(0.35f);
    glowLbl->setAnchorPoint({0.f, 0.5f});
    glowLbl->setPosition({rx - 114.f, win.height - 216.f});
    addChild(glowLbl);

    // ---------------------------------------------------------- bottom buttons
    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    addChild(menu);

    auto addBtn = [&](char const* key, SEL_MenuHandler cb, float x, float y, int w, char const* tex) {
        auto b = CCMenuItemSpriteExtra::create(makeBtn(tr(key).c_str(), w, 30.f, 0.6f, tex), this, cb);
        b->setPosition({x, y});
        menu->addChild(b);
    };
    addBtn("analyze",  menu_selector(AutoDecoLayer::onAnalyze),  win.width * 0.22f, win.height * 0.57f - 112.f, 110, "GJ_button_02.png");
    addBtn("generate", menu_selector(AutoDecoLayer::onGenerate), rx, 62.f, 170, "GJ_button_01.png");
    addBtn("clear",    menu_selector(AutoDecoLayer::onClear),    rx - 120.f, 28.f, 110, "GJ_button_06.png");
    addBtn("unhide",   menu_selector(AutoDecoLayer::onUnhide),   rx + 60.f, 28.f, 170, "GJ_button_04.png");

    auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    auto backBtn = CCMenuItemSpriteExtra::create(backSpr, this, menu_selector(AutoDecoLayer::onBack));
    backBtn->setPosition({24.f, win.height - 24.f});
    menu->addChild(backBtn);

    // ---------------------------------------------------------- status
    m_status = CCLabelBMFont::create("", "chatFont.fnt");
    m_status->setScale(0.8f);
    m_status->setPosition({win.width / 2, 104.f});
    addChild(m_status);

    m_spinner = LoadingSpinner::create(28.f);
    m_spinner->setPosition({win.width / 2, 130.f});
    m_spinner->setVisible(false);
    addChild(m_spinner);

    setStatus(tr("ready"));
    // show stats immediately so the user sees the level was "shared" with the AI
    auto col = collectFromEditor(m_editor, optionsFromSettings().editorLayer);
    refreshStats(analyze(std::move(col.raw)));
    return true;
}

// ------------------------------------------------------------------ helpers
void AutoDecoLayer::setStatus(std::string const& text, bool error) {
    m_status->setString(text.c_str());
    m_status->setColor(error ? ccColor3B{255, 110, 110} : ccColor3B{255, 255, 255});
    m_status->limitLabelWidth(CCDirector::sharedDirector()->getWinSize().width - 40.f, 0.8f, 0.3f);
}

void AutoDecoLayer::setBusy(bool busy) {
    m_busy = busy;
    m_spinner->setVisible(busy);
}

void AutoDecoLayer::refreshStats(Analysis const& a) {
    m_stats->setString(describeStats(a).c_str());
}

// ------------------------------------------------------------------ callbacks
void AutoDecoLayer::keyBackClicked() { onBack(nullptr); }

void AutoDecoLayer::onBack(CCObject*) {
    CCDirector::sharedDirector()->popSceneWithTransition(0.4f, PopTransition::kPopTransitionFade);
}

void AutoDecoLayer::onToggleHide(CCObject*) {
    // callback fires before the toggler flips its state, so the new value is the inverse
    Mod::get()->setSettingValue<bool>("hide-originals", !m_hideToggle->isToggled());
}
void AutoDecoLayer::onToggleGlow(CCObject*) {
    Mod::get()->setSettingValue<bool>("use-glow", !m_glowToggle->isToggled());
}

void AutoDecoLayer::onPreset(CCObject* sender) {
    int idx = static_cast<CCNode*>(sender)->getTag();
    if (idx < 0 || idx >= static_cast<int>(std::size(kPresets))) return;
    bool en = Mod::get()->getSettingValue<std::string>("language") == "en";
    m_input->setString(en ? kPresets[idx].promptEn : kPresets[idx].promptTr);
}

void AutoDecoLayer::onAnalyze(CCObject*) {
    auto col = collectFromEditor(m_editor, optionsFromSettings().editorLayer);
    auto a = analyze(std::move(col.raw));
    refreshStats(a);
    setStatus(a.empty() ? tr("no_objects") : tr("analyzed"), a.empty());
}

void AutoDecoLayer::onClear(CCObject*) {
    int n = removeGenerated(m_editor, optionsFromSettings().editorLayer);
    setStatus(tr("cleared") + std::to_string(n));
}

void AutoDecoLayer::onUnhide(CCObject*) {
    int n = unhideOriginals(m_editor, optionsFromSettings().editorLayer);
    setStatus(tr("unhidden") + std::to_string(n));
}

void AutoDecoLayer::onGenerate(CCObject*) {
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

    // ---- share the level with the AI: summary + wish
    auto summary = summarizeForAI(analysis, 600);
    auto body = buildRequestBody(model, buildSystemPrompt(opt.allowedExtraIds), buildUserPrompt(summary, wish));

    setBusy(true);
    setStatus(tr("asking_ai"));
    WeakRef<AutoDecoLayer> self = this;
    postJsonAsync(url, key, body, [self, offline](int code, std::string text) {
        auto layer = self.lock();
        if (!layer) return; // user left the screen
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

void AutoDecoLayer::applyStyle(Style const& style, std::string const& note) {
    auto opt = optionsFromSettings();
    // re-collect right before applying so object handles are fresh
    auto col = collectFromEditor(m_editor, opt.editorLayer);
    auto analysis = analyze(col.raw);
    if (analysis.empty()) { setStatus(tr("no_objects"), true); return; }

    auto gen = generate(analysis, style, opt);
    applyToEditor(m_editor, col, gen);
    refreshStats(analysis);
    setStatus(tr("applied") + "  [" + note + "]  " + gen.report());
}

} // namespace autodeco
