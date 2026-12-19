#pragma once
#include <functional>
#include <string>

namespace autodeco {

/// Async HTTPS POST (JSON). `done(httpCode, body)` runs on the game's main thread.
/// httpCode is 0 when the request failed before getting a response.
void postJsonAsync(std::string url, std::string apiKey, std::string body,
                   std::function<void(int httpCode, std::string body)> done);

} // namespace autodeco
