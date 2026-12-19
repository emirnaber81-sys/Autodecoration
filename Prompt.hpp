#pragma once
#include <string>
#include <vector>

namespace autodeco {

/// System prompt describing the task + the exact JSON schema the mod understands.
std::string buildSystemPrompt(std::vector<int> const& allowedExtraIds);

/// User message = level summary JSON + the creator's wish (any language).
std::string buildUserPrompt(std::string const& levelSummaryJson, std::string const& userWish);

/// OpenAI-compatible /chat/completions body (works with Gemini, OpenRouter, Groq, OpenAI, ...).
std::string buildRequestBody(std::string const& model, std::string const& system, std::string const& user);

struct ParsedResponse {
    bool ok = false;
    std::string content; // assistant text
    std::string error;   // provider error message if any
};
ParsedResponse parseChatResponse(std::string const& body);

} // namespace autodeco
