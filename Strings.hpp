#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include <unordered_map>

// UI strings. Turkish text is intentionally ASCII-only because GD's bitmap fonts miss s/g/i with cedilla/breve/dot.
namespace autodeco {

inline std::string tr(char const* key) {
    using geode::Mod;
    static const std::unordered_map<std::string, std::pair<char const*, char const*>> table = {
        // key                 Turkish (ASCII)                                  English
        {"title",        {"AI Otomatik Dekor",                              "AI Auto Decoration"}},
        {"stats_title",  {"Level Analizi",                                  "Level Analysis"}},
        {"analyze",      {"Analiz Et",                                      "Analyze"}},
        {"generate",     {"Dekor Olustur",                                  "Generate Deco"}},
        {"clear",        {"Dekoru Sil",                                     "Remove Deco"}},
        {"unhide",       {"Orijinalleri Goster",                            "Show Originals"}},
        {"prompt_label", {"Nasil bir level istiyorsun?",                    "What kind of level do you want?"}},
        {"prompt_hint",  {"ornek: cehennem temali guzel volkanik arka planli bir level",
                          "e.g. hell themed level with a beautiful volcanic background"}},
        {"hide_toggle",  {"Orijinalleri gizle (Extra > Hide)",              "Hide originals (Extra > Hide)"}},
        {"glow_toggle",  {"Glow kullan",                                    "Use glow"}},
        {"ready",        {"Hazir. Bir prompt yaz ve Dekor Olustur'a bas.",  "Ready. Type a prompt and press Generate Deco."}},
        {"no_objects",   {"Levelde blok/spike bulunamadi.",                 "No blocks/spikes found in the level."}},
        {"empty_prompt", {"Once bir prompt yaz.",                           "Please type a prompt first."}},
        {"analyzed",     {"Level analiz edildi.",                           "Level analyzed."}},
        {"asking_ai",    {"AI levelini inceliyor...",                       "AI is studying your level..."}},
        {"offline",      {"API key yok: yerlesik (offline) stil kullanildi.","No API key: used built-in (offline) style."}},
        {"ai_failed",    {"AI hatasi, offline stil kullanildi: ",           "AI failed, used offline style: "}},
        {"ai_bad_json",  {"AI cevabi anlasilamadi, offline stil kullanildi.","AI reply unreadable, used offline style."}},
        {"applied",      {"Dekor eklendi! Editore donup CTRL+Z ile geri alabilirsin.",
                          "Deco added! Go back to the editor, CTRL+Z undoes it."}},
        {"cleared",      {"Mod dekoru silindi: ",                           "Mod deco removed: "}},
        {"unhidden",     {"Gorunur yapildi: ",                              "Made visible: "}},
        {"busy",         {"Zaten calisiyor...",                             "Already working..."}},
        {"p_hell",       {"Cehennem",                                       "Hell"}},
        {"p_ice",        {"Buz",                                            "Ice"}},
        {"p_forest",     {"Orman",                                          "Forest"}},
        {"p_neon",       {"Neon",                                           "Neon"}},
        {"p_space",      {"Uzay",                                           "Space"}},
        {"p_desert",     {"Col",                                            "Desert"}},
        {"p_ocean",      {"Deniz",                                          "Ocean"}},
    };
    auto it = table.find(key);
    if (it == table.end()) return key;
    bool en = Mod::get()->getSettingValue<std::string>("language") == "en";
    return en ? it->second.second : it->second.first;
}

} // namespace autodeco
