#pragma once
#include "Types.hpp"
#include <string>
#include <optional>

namespace autodeco {

/// Offline fallback: picks a preset from keywords (Turkish + English) in the prompt.
Style presetFromPrompt(std::string const& prompt);

/// Parses the JSON object the AI returned. Missing fields fall back to `base`.
/// Returns nullopt when no JSON object could be found at all.
std::optional<Style> parseStyleFromAI(std::string const& aiText, Style base);

/// "B5".."T4" -> save-string z layer value. Unknown names return `fallback`.
int zLayerFromName(std::string const& name, int fallback);

} // namespace autodeco
