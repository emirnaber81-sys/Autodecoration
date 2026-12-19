// Tiny dependency-free JSON reader/writer helpers used for AI responses.
// Tolerant on purpose: AI models often wrap JSON in ```json fences or add prose.
#pragma once
#include <string>
#include <string_view>
#include <vector>
#include <utility>
#include <optional>
#include <cstdlib>
#include <cstdint>
#include <cstdio>

namespace autodeco::json {

struct Value {
    enum class Type { Null, Bool, Number, String, Array, Object };
    Type type = Type::Null;
    bool b = false;
    double n = 0;
    std::string s;
    std::vector<Value> arr;
    std::vector<std::pair<std::string, Value>> obj;

    bool isObject() const { return type == Type::Object; }
    bool isArray() const { return type == Type::Array; }
    bool isString() const { return type == Type::String; }
    bool isNumber() const { return type == Type::Number; }
    bool isBool() const { return type == Type::Bool; }

    Value const* get(std::string_view key) const {
        if (type != Type::Object) return nullptr;
        for (auto const& kv : obj) if (kv.first == key) return &kv.second;
        return nullptr;
    }
    double num(double def = 0) const { return type == Type::Number ? n : def; }
    std::string str(std::string def = "") const { return type == Type::String ? s : def; }
    bool boolean(bool def = false) const { return type == Type::Bool ? b : def; }
};

namespace detail {
struct Parser {
    std::string_view s;
    size_t i = 0;
    int depth = 0;

    void ws() {
        while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) ++i;
    }
    static void appendUtf8(std::string& out, uint32_t cp) {
        if (cp < 0x80) out += char(cp);
        else if (cp < 0x800) { out += char(0xC0 | (cp >> 6)); out += char(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) {
            out += char(0xE0 | (cp >> 12)); out += char(0x80 | ((cp >> 6) & 0x3F)); out += char(0x80 | (cp & 0x3F));
        } else {
            out += char(0xF0 | (cp >> 18)); out += char(0x80 | ((cp >> 12) & 0x3F));
            out += char(0x80 | ((cp >> 6) & 0x3F)); out += char(0x80 | (cp & 0x3F));
        }
    }
    bool hex4(uint32_t& out) {
        if (i + 4 > s.size()) return false;
        out = 0;
        for (int k = 0; k < 4; ++k) {
            char c = s[i++];
            out <<= 4;
            if (c >= '0' && c <= '9') out |= c - '0';
            else if (c >= 'a' && c <= 'f') out |= c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') out |= c - 'A' + 10;
            else return false;
        }
        return true;
    }
    bool parseString(std::string& out) {
        if (i >= s.size() || s[i] != '"') return false;
        ++i;
        while (i < s.size()) {
            char c = s[i++];
            if (c == '"') return true;
            if (c != '\\') { out += c; continue; }
            if (i >= s.size()) return false;
            char e = s[i++];
            switch (e) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    uint32_t cp;
                    if (!hex4(cp)) return false;
                    if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < s.size() && s[i] == '\\' && s[i + 1] == 'u') {
                        i += 2;
                        uint32_t lo;
                        if (!hex4(lo)) return false;
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    }
                    appendUtf8(out, cp);
                    break;
                }
                default: return false;
            }
        }
        return false;
    }
    bool parseValue(Value& out) {
        if (++depth > 64) return false;
        struct Guard { int& d; ~Guard() { --d; } } guard{depth};
        ws();
        if (i >= s.size()) return false;
        char c = s[i];
        if (c == '{') {
            ++i; out.type = Value::Type::Object;
            ws();
            if (i < s.size() && s[i] == '}') { ++i; return true; }
            while (true) {
                ws();
                std::string key;
                if (!parseString(key)) return false;
                ws();
                if (i >= s.size() || s[i] != ':') return false;
                ++i;
                Value v;
                if (!parseValue(v)) return false;
                out.obj.emplace_back(std::move(key), std::move(v));
                ws();
                if (i >= s.size()) return false;
                if (s[i] == ',') { ++i; continue; }
                if (s[i] == '}') { ++i; return true; }
                return false;
            }
        }
        if (c == '[') {
            ++i; out.type = Value::Type::Array;
            ws();
            if (i < s.size() && s[i] == ']') { ++i; return true; }
            while (true) {
                Value v;
                if (!parseValue(v)) return false;
                out.arr.push_back(std::move(v));
                ws();
                if (i >= s.size()) return false;
                if (s[i] == ',') { ++i; continue; }
                if (s[i] == ']') { ++i; return true; }
                return false;
            }
        }
        if (c == '"') { out.type = Value::Type::String; return parseString(out.s); }
        if (s.substr(i, 4) == "true") { i += 4; out.type = Value::Type::Bool; out.b = true; return true; }
        if (s.substr(i, 5) == "false") { i += 5; out.type = Value::Type::Bool; out.b = false; return true; }
        if (s.substr(i, 4) == "null") { i += 4; out.type = Value::Type::Null; return true; }
        // number
        size_t start = i;
        if (i < s.size() && (s[i] == '-' || s[i] == '+')) ++i;
        while (i < s.size() && ((s[i] >= '0' && s[i] <= '9') || s[i] == '.' || s[i] == 'e' || s[i] == 'E' ||
                                s[i] == '-' || s[i] == '+')) ++i;
        if (i == start) return false;
        std::string tmp(s.substr(start, i - start));
        char* end = nullptr;
        out.n = std::strtod(tmp.c_str(), &end);
        if (end == tmp.c_str()) return false;
        out.type = Value::Type::Number;
        return true;
    }
};
} // namespace detail

/// Parses one JSON value starting at the beginning of `text` (trailing text is ignored).
inline std::optional<Value> parse(std::string_view text) {
    detail::Parser p{text};
    Value v;
    if (!p.parseValue(v)) return std::nullopt;
    return v;
}

/// Finds the first '{' in `text` that starts a parsable JSON object (handles ```json fences and chatter).
inline std::optional<Value> extractObject(std::string_view text) {
    size_t pos = 0;
    while ((pos = text.find('{', pos)) != std::string_view::npos) {
        if (auto v = parse(text.substr(pos)); v && v->isObject()) return v;
        ++pos;
    }
    return std::nullopt;
}

inline std::string escape(std::string_view in) {
    std::string out;
    out.reserve(in.size() + 8);
    for (unsigned char c : in) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) { char buf[8]; std::snprintf(buf, sizeof buf, "\\u%04x", c); out += buf; }
                else out += char(c);
        }
    }
    return out;
}

} // namespace autodeco::json
