#include "Style.hpp"
#include "Json.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace autodeco {

static std::string lower(std::string s) {
    for (auto& c : s) c = char(std::tolower((unsigned char)c));
    return s;
}
static bool has(std::string const& s, char const* needle) { return s.find(needle) != std::string::npos; }

int zLayerFromName(std::string const& name, int fallback) {
    std::string n = name;
    for (auto& c : n) c = char(std::toupper((unsigned char)c));
    if (n == "B5") return -5;
    if (n == "B4") return -3;
    if (n == "B3") return -1;
    if (n == "B2") return 1;
    if (n == "B1") return 3;
    if (n == "T1") return 5;
    if (n == "T2") return 7;
    if (n == "T3") return 9;
    if (n == "T4") return 11;
    return fallback;
}

static RGBA rgb(int r, int g, int b, float a = 1.f) { return RGBA{r, g, b, a}; }

Style presetFromPrompt(std::string const& promptRaw) {
    std::string p = lower(promptRaw);
    Style s;
    // ---- Hell / volcano / lava / fire
    if (has(p, "cehennem") || has(p, "volkan") || has(p, "lav") || has(p, "hell") || has(p, "volcan") ||
        has(p, "fire") || has(p, "ate\xC5\x9F") || has(p, "ates") || has(p, "magma") || has(p, "inferno")) {
        s.theme = "hell / volcanic";
        s.background = rgb(38, 7, 5);
        s.ground = rgb(22, 5, 4);
        s.fill = rgb(46, 14, 10);
        s.detail = rgb(125, 28, 12);
        s.glow = rgb(255, 85, 15, 0.75f);
        s.accent = rgb(255, 120, 20);
        s.ember = rgb(255, 175, 45);
        s.mountain = rgb(66, 16, 10);
        s.hazard = rgb(255, 55, 20);
        s.hazardGlow = rgb(255, 130, 0, 0.7f);
        s.topSpikeDensity = 0.10f;
        s.hangDensity = 0.30f;
        s.emberCount = 110;
        s.mountainCount = 9;
        s.mountainMin = 4; s.mountainMax = 10;
    }
    // ---- Ice / snow
    else if (has(p, "buz") || has(p, "kar ") || has(p, "karl") || has(p, " ice") || has(p, "ice ") || has(p, "snow") ||
             has(p, "frost") || has(p, "winter") || has(p, "donmu")) {
        s.theme = "ice / snow";
        s.background = rgb(10, 28, 50);
        s.ground = rgb(8, 20, 38);
        s.fill = rgb(40, 85, 130);
        s.detail = rgb(130, 200, 240);
        s.glow = rgb(120, 220, 255, 0.7f);
        s.accent = rgb(235, 250, 255);
        s.ember = rgb(220, 245, 255);
        s.mountain = rgb(22, 52, 86);
        s.hazard = rgb(150, 230, 255);
        s.hazardGlow = rgb(90, 200, 255, 0.7f);
        s.topSpikeDensity = 0.08f;
        s.hangDensity = 0.35f;
        s.emberCount = 120; s.emberMin = 0.06f; s.emberMax = 0.2f;
        s.mountainCount = 8;
    }
    // ---- Forest / nature
    else if (has(p, "orman") || has(p, "forest") || has(p, "do\xC4\x9F" "a") || has(p, "doga") || has(p, "nature") ||
             has(p, "jungle") || has(p, "a\xC4\x9F" "a\xC3\xA7") || has(p, "grass")) {
        s.theme = "forest";
        s.background = rgb(8, 30, 20);
        s.ground = rgb(6, 20, 12);
        s.fill = rgb(40, 28, 20);
        s.detail = rgb(80, 60, 35);
        s.glow = rgb(120, 255, 120, 0.45f);
        s.accent = rgb(70, 190, 60);
        s.ember = rgb(190, 255, 120);
        s.mountain = rgb(14, 52, 34);
        s.hazard = rgb(110, 200, 60);
        s.hazardGlow = rgb(160, 255, 90, 0.5f);
        s.crustThickness = 0.3f;
        s.topSpikeDensity = 0.25f; s.topSpikeMin = 0.2f; s.topSpikeMax = 0.45f;
        s.hangDensity = 0.12f;
        s.emberCount = 70;
    }
    // ---- Neon / cyber
    else if (has(p, "neon") || has(p, "siber") || has(p, "cyber") || has(p, "synth") || has(p, "retro") ||
             has(p, "future")) {
        s.theme = "neon / cyber";
        s.background = rgb(10, 5, 28);
        s.ground = rgb(6, 3, 18);
        s.fill = rgb(18, 12, 44);
        s.detail = rgb(60, 40, 130);
        s.glow = rgb(255, 40, 200, 0.85f);
        s.accent = rgb(0, 240, 255);
        s.ember = rgb(255, 80, 220);
        s.mountain = rgb(30, 14, 70);
        s.hazard = rgb(255, 40, 140);
        s.hazardGlow = rgb(0, 240, 255, 0.7f);
        s.topSpikeDensity = 0.f;
        s.hangDensity = 0.1f;
        s.emberCount = 60;
        s.mountainCount = 6;
    }
    // ---- Space
    else if (has(p, "uzay") || has(p, "space") || has(p, "galaks") || has(p, "galaxy") || has(p, "yildiz") ||
             has(p, "y\xC4\xB1ld\xC4\xB1z") || has(p, "stars")) {
        s.theme = "space";
        s.background = rgb(4, 4, 16);
        s.ground = rgb(3, 3, 10);
        s.fill = rgb(28, 28, 52);
        s.detail = rgb(80, 90, 150);
        s.glow = rgb(140, 120, 255, 0.7f);
        s.accent = rgb(200, 190, 255);
        s.ember = rgb(255, 255, 255);
        s.mountain = rgb(20, 18, 46);
        s.hazard = rgb(255, 120, 200);
        s.hazardGlow = rgb(170, 110, 255, 0.7f);
        s.hangDensity = 0.05f;
        s.emberCount = 160; s.emberMin = 0.04f; s.emberMax = 0.15f;
        s.mountainCount = 5;
    }
    // ---- Desert
    else if (has(p, "desert") || has(p, "\xC3\xA7\xC3\xB6l") || has(p, "col ") || has(p, "sand") || has(p, "kum")) {
        s.theme = "desert";
        s.background = rgb(70, 36, 16);
        s.ground = rgb(48, 24, 10);
        s.fill = rgb(150, 96, 48);
        s.detail = rgb(200, 150, 80);
        s.glow = rgb(255, 190, 90, 0.5f);
        s.accent = rgb(235, 200, 120);
        s.ember = rgb(255, 225, 150);
        s.mountain = rgb(110, 60, 28);
        s.hazard = rgb(190, 110, 50);
        s.hazardGlow = rgb(255, 170, 70, 0.5f);
        s.hangDensity = 0.05f;
        s.topSpikeDensity = 0.05f;
        s.emberCount = 40;
    }
    // ---- Ocean
    else if (has(p, "deniz") || has(p, "okyanus") || has(p, "ocean") || has(p, "sea") || has(p, "water")) {
        s.theme = "ocean";
        s.background = rgb(4, 30, 54);
        s.ground = rgb(3, 20, 38);
        s.fill = rgb(20, 70, 100);
        s.detail = rgb(60, 150, 170);
        s.glow = rgb(60, 220, 230, 0.6f);
        s.accent = rgb(120, 240, 230);
        s.ember = rgb(180, 245, 255);
        s.mountain = rgb(10, 48, 80);
        s.hazard = rgb(255, 110, 120);
        s.hazardGlow = rgb(255, 150, 140, 0.6f);
        s.hangDensity = 0.2f;
        s.emberCount = 90; s.emberMin = 0.05f; s.emberMax = 0.18f;
    }
    // ---- Default: dark with warm accent
    else {
        s.theme = "dark";
        s.background = rgb(14, 14, 24);
        s.ground = rgb(10, 10, 18);
        s.fill = rgb(32, 34, 54);
        s.detail = rgb(80, 86, 130);
        s.glow = rgb(130, 150, 255, 0.6f);
        s.accent = rgb(255, 200, 90);
        s.ember = rgb(255, 220, 140);
        s.mountain = rgb(22, 24, 42);
        s.hazard = rgb(255, 90, 90);
        s.hazardGlow = rgb(255, 140, 100, 0.6f);
    }
    return s;
}

// ---------------------------------------------------------------- AI parsing
namespace {
float clampf(double v, float lo, float hi) { return float(std::min<double>(hi, std::max<double>(lo, v))); }
int clampi(double v, int lo, int hi) { return int(std::min<double>(hi, std::max<double>(lo, std::floor(v)))); }

bool readColor(json::Value const* v, RGBA& out) {
    if (!v || !v->isArray() || v->arr.size() < 3) return false;
    for (int i = 0; i < 3; ++i) if (!v->arr[i].isNumber()) return false;
    out.r = clampi(v->arr[0].n, 0, 255);
    out.g = clampi(v->arr[1].n, 0, 255);
    out.b = clampi(v->arr[2].n, 0, 255);
    if (v->arr.size() >= 4 && v->arr[3].isNumber()) out.a = clampf(v->arr[3].n, 0.f, 1.f);
    return true;
}
void readSection(json::Value const* root, char const* key,
                 std::initializer_list<std::pair<char const*, float*>> floats) {
    auto sec = root->get(key);
    if (!sec || !sec->isObject()) return;
    for (auto const& [name, ptr] : floats)
        if (auto f = sec->get(name); f && f->isNumber()) *ptr = float(f->n);
}
} // namespace

std::optional<Style> parseStyleFromAI(std::string const& aiText, Style s) {
    auto rootOpt = json::extractObject(aiText);
    if (!rootOpt) return std::nullopt;
    auto const* root = &*rootOpt;

    if (auto t = root->get("theme"); t && t->isString()) s.theme = t->s;

    RGBA tmp;
    if (readColor(root->get("background"), tmp)) { tmp.a = 1.f; s.background = tmp; }
    if (readColor(root->get("ground"), tmp)) { tmp.a = 1.f; s.ground = tmp; }

    if (auto cols = root->get("colors"); cols && cols->isObject()) {
        readColor(cols->get("fill"), s.fill);
        readColor(cols->get("detail"), s.detail);
        readColor(cols->get("glow"), s.glow);
        readColor(cols->get("accent"), s.accent);
        readColor(cols->get("ember"), s.ember);
        readColor(cols->get("mountain"), s.mountain);
        readColor(cols->get("hazard"), s.hazard);
        readColor(cols->get("hazard_glow"), s.hazardGlow);
    }

    if (auto g = root->get("glow"); g && g->isObject()) {
        if (auto e = g->get("enabled"); e && e->isBool()) s.glowEnabled = e->b;
        if (auto sc = g->get("scale"); sc && sc->isNumber()) s.glowScale = clampf(sc->n, 1.02f, 1.6f);
    }
    if (auto c = root->get("crust"); c && c->isObject()) {
        if (auto e = c->get("enabled"); e && e->isBool()) s.crustEnabled = e->b;
        if (auto t = c->get("thickness"); t && t->isNumber()) s.crustThickness = clampf(t->n, 0.05f, 0.6f);
    }
    readSection(root, "top_spikes", {{"density", &s.topSpikeDensity}, {"min", &s.topSpikeMin}, {"max", &s.topSpikeMax}});
    readSection(root, "hanging_spikes", {{"density", &s.hangDensity}, {"min", &s.hangMin}, {"max", &s.hangMax}});
    if (auto e = root->get("embers"); e && e->isObject()) {
        if (auto c = e->get("count"); c && c->isNumber()) s.emberCount = clampi(c->n, 0, 400);
        if (auto v = e->get("min"); v && v->isNumber()) s.emberMin = float(v->n);
        if (auto v = e->get("max"); v && v->isNumber()) s.emberMax = float(v->n);
    }
    if (auto m = root->get("mountains"); m && m->isObject()) {
        if (auto c = m->get("count"); c && c->isNumber()) s.mountainCount = clampi(c->n, 0, 40);
        if (auto v = m->get("min"); v && v->isNumber()) s.mountainMin = float(v->n);
        if (auto v = m->get("max"); v && v->isNumber()) s.mountainMax = float(v->n);
    }

    // sanitize ranges
    s.topSpikeDensity = clampf(s.topSpikeDensity, 0.f, 1.f);
    s.hangDensity = clampf(s.hangDensity, 0.f, 1.f);
    s.topSpikeMin = clampf(s.topSpikeMin, 0.1f, 3.f); s.topSpikeMax = clampf(std::max(s.topSpikeMax, s.topSpikeMin), 0.1f, 3.f);
    s.hangMin = clampf(s.hangMin, 0.1f, 3.f); s.hangMax = clampf(std::max(s.hangMax, s.hangMin), 0.1f, 3.f);
    s.emberMin = clampf(s.emberMin, 0.02f, 2.f); s.emberMax = clampf(std::max(s.emberMax, s.emberMin), 0.02f, 2.f);
    s.mountainMin = clampf(s.mountainMin, 0.5f, 20.f); s.mountainMax = clampf(std::max(s.mountainMax, s.mountainMin), 0.5f, 20.f);

    s.extras.clear();
    if (auto ex = root->get("extras"); ex && ex->isArray()) {
        for (auto const& e : ex->arr) {
            if (!e.isObject() || s.extras.size() >= 150) continue;
            ExtraObject o;
            auto id = e.get("id");
            if (!id || !id->isNumber()) continue;
            o.id = int(id->n);
            if (auto v = e.get("x"); v && v->isNumber()) o.gx = float(v->n); else continue;
            if (auto v = e.get("y"); v && v->isNumber()) o.gy = float(v->n); else continue;
            if (auto v = e.get("scale"); v && v->isNumber()) o.scale = clampf(v->n, 0.05f, 20.f);
            if (auto v = e.get("rot"); v && v->isNumber()) o.rot = float(v->n);
            if (auto v = e.get("color"); v && v->isString()) o.color = v->s;
            if (auto v = e.get("layer"); v && v->isString()) o.layer = v->s;
            s.extras.push_back(std::move(o));
        }
    }
    return s;
}

} // namespace autodeco
