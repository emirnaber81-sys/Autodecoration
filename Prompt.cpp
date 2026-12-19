#include "Prompt.hpp"
#include "Json.hpp"
#include <sstream>

namespace autodeco {

std::string buildSystemPrompt(std::vector<int> const& ids) {
    std::ostringstream idList;
    for (size_t i = 0; i < ids.size(); ++i) idList << (i ? "," : "") << ids[i];

    std::ostringstream o;
    o << R"(You are the decoration brain of a Geometry Dash level-editor mod.
You receive (1) a JSON summary of a level's gameplay objects (blocks as horizontal runs, spikes/hazards, slopes) and
(2) a creator's wish for the theme of the decoration (it can be in any language, e.g. Turkish).
Analyse the layout (platforms, gaps, ceilings, spike clusters) and design a coherent visual style that fits the wish.
The mod itself will copy every block/spike, recolour it, add glow halos, crust strips on open tops, decorative spikes,
background mountains and floating particles. You only decide the STYLE and optional hand placed extras.

Reply with ONE JSON object and nothing else (no markdown, no prose). Schema (all fields optional, RGB 0-255, alpha 0-1):
{
 "theme": "short name",
 "background": [r,g,b], "ground": [r,g,b],
 "colors": {"fill":[r,g,b,a],"detail":[r,g,b,a],"glow":[r,g,b,a],"accent":[r,g,b,a],"ember":[r,g,b,a],
            "mountain":[r,g,b,a],"hazard":[r,g,b,a],"hazard_glow":[r,g,b,a]},
 "glow": {"enabled": true, "scale": 1.15},
 "crust": {"enabled": true, "thickness": 0.2},
 "top_spikes": {"density": 0.1, "min": 0.3, "max": 0.6},
 "hanging_spikes": {"density": 0.25, "min": 0.4, "max": 1.0},
 "embers": {"count": 80, "min": 0.08, "max": 0.3},
 "mountains": {"count": 8, "min": 3, "max": 8},
 "extras": [{"id": 1, "x": 12, "y": 4, "scale": 1, "rot": 0, "color": "accent", "layer": "B1"}]
}
Rules:
- "fill" = block body, "detail" = block secondary colour, "accent" = crust/top highlights, "ember" = floating particles,
  "mountain" = far background silhouettes, "hazard" = recoloured spikes, "*_glow" = halo colours (use alpha 0.4-0.9).
- Keep contrast: spikes (hazard) must stay clearly readable against the blocks and background.
- Pick dark, low-saturation fill/background and bright glow/accent unless the wish says otherwise.
- "extras" are optional decorative pieces in grid cell coordinates (same coordinate system as the summary, y up),
  max 40, id MUST be one of [)" << idList.str() << R"(], color one of fill|detail|glow|accent|ember|mountain|hazard|hazard_glow,
  layer one of B5,B4,B3,B2,B1,T1,T2,T3,T4 (B* behind the player, T* in front). Place extras away from the player path.
- Output valid JSON only.)";
    return o.str();
}

std::string buildUserPrompt(std::string const& levelSummaryJson, std::string const& wish) {
    return "LEVEL SUMMARY:\n" + levelSummaryJson + "\n\nCREATOR WISH:\n" + wish +
           "\n\nReturn the style JSON now.";
}

std::string buildRequestBody(std::string const& model, std::string const& system, std::string const& user) {
    std::ostringstream o;
    o << "{\"model\":\"" << json::escape(model) << "\",\"temperature\":0.7,\"messages\":["
      << "{\"role\":\"system\",\"content\":\"" << json::escape(system) << "\"},"
      << "{\"role\":\"user\",\"content\":\"" << json::escape(user) << "\"}]}";
    return o.str();
}

ParsedResponse parseChatResponse(std::string const& body) {
    ParsedResponse r;
    auto v = json::parse(body);
    if (!v || !v->isObject()) { r.error = "Response was not JSON"; return r; }

    // Some providers return an array wrapper for errors, others an object.
    if (auto err = v->get("error")) {
        if (err->isObject()) {
            if (auto m = err->get("message")) r.error = m->str();
        } else if (err->isString()) r.error = err->s;
        if (!r.error.empty()) return r;
    }
    auto choices = v->get("choices");
    if (!choices || !choices->isArray() || choices->arr.empty()) { r.error = "No choices in response"; return r; }
    auto msg = choices->arr[0].get("message");
    auto content = msg ? msg->get("content") : nullptr;
    if (!content || !content->isString()) { r.error = "No message content in response"; return r; }
    r.ok = true;
    r.content = content->s;
    return r;
}

} // namespace autodeco
