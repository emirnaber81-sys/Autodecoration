#include "AIClient.hpp"
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <thread>

using namespace geode::prelude;

namespace autodeco {

void postJsonAsync(std::string url, std::string apiKey, std::string body,
                   std::function<void(int, std::string)> done) {
    std::thread([url = std::move(url), apiKey = std::move(apiKey), body = std::move(body),
                 done = std::move(done)]() mutable {
        web::WebRequest req;
        req.header("Content-Type", "application/json");
        if (!apiKey.empty()) req.header("Authorization", "Bearer " + apiKey);
        req.bodyString(body);
        auto res = req.postSync(url);
        int code = res.code();
        std::string text = res.string().unwrapOr("");
        queueInMainThread([done = std::move(done), code, text = std::move(text)]() mutable {
            done(code, std::move(text));
        });
    }).detach();
}

} // namespace autodeco
