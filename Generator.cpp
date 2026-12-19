#include "Generator.hpp"
#include "Style.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <random>
#include <set>
#include <sstream>

namespace autodeco {
namespace {

// Channel slots relative to GenOptions::channelStart
enum Slot { sFill = 0, sDetail, sGlow, sAccent, sEmber, sMountain, sHazard, sHazardGlow, sCount };

std::string fmt(float v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.3f", v);
    std::string s = buf;
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    if (s.empty() || s == "-0") s = "0";
    return s;
}

struct Obj {
    std::string s;
    Obj(int id, float x, float y) { s = "1," + std::to_string(id) + ",2," + fmt(x) + ",3," + fmt(y); }
    Obj& kv(int key, float v) { s += "," + std::to_string(key) + "," + fmt(v); return *this; }
    Obj& kvi(int key, int v) { s += "," + std::to_string(key) + "," + std::to_string(v); return *this; }
    std::string done() { return s + ";"; }
};

// save-string keys (verified against GD 2.2 object properties)
constexpr int K_ROT = 6, K_FLIPX = 4, K_FLIPY = 5, K_EDITOR_LAYER = 20, K_COLOR1 = 21, K_COLOR2 = 22,
              K_ZLAYER = 24, K_ZORDER = 25, K_SCALEX = 128, K_SCALEY = 129, K_NO_TOUCH = 121;

struct Sink {
    GenResult& r;
    size_t cap;
    bool full() const { return r.objects.size() >= cap; }
    bool add(std::string s) {
        if (full()) { r.truncated = true; return false; }
        r.objects.push_back(std::move(s));
        return true;
    }
};

} // namespace

std::string GenResult::report() const {
    std::ostringstream o;
    o << objects.size() << " objects: " << fills << " fill, " << glows << " glow, " << crust << " crust, "
      << spikes << " spikes, " << mountains << " mountains, " << embers << " embers, " << extras << " extras, "
      << triggers << " triggers";
    if (truncated) o << " (limit reached)";
    return o.str();
}

GenResult generate(Analysis const& a, Style const& st, GenOptions const& opt) {
    GenResult res;
    if (a.empty()) return res;
    Sink sink{res, size_t(std::max(50, opt.maxObjects))};
    std::mt19937 rng(opt.seed);
    auto rnd = [&](float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng); };
    auto chance = [&](float p) { return p > 0.f && rnd(0.f, 1.f) < p; };

    auto ch = [&](int slot) { return opt.channelStart + slot; };
    auto channelByName = [&](std::string const& n) {
        if (n == "fill") return ch(sFill);
        if (n == "detail") return ch(sDetail);
        if (n == "glow") return ch(sGlow);
        if (n == "ember") return ch(sEmber);
        if (n == "mountain") return ch(sMountain);
        if (n == "hazard") return ch(sHazard);
        if (n == "hazard_glow") return ch(sHazardGlow);
        return ch(sAccent);
    };

    float minXw = a.minX - 30.f;
    float baseY = a.minY - 15.f; // lowest bottom edge of any object

    // helper that applies common decoration flags
    auto decorate = [&](Obj& o, int c1, int c2, int z, int zorder) {
        o.kvi(K_EDITOR_LAYER, opt.editorLayer).kvi(K_NO_TOUCH, 1).kvi(K_COLOR1, c1).kvi(K_COLOR2, c2)
            .kvi(K_ZLAYER, z).kvi(K_ZORDER, zorder);
    };
    auto transform = [&](Obj& o, RawObject const& src, float mul) {
        if (src.rot != 0.f) o.kv(K_ROT, src.rot);
        if (src.flipX) o.kvi(K_FLIPX, 1);
        if (src.flipY) o.kvi(K_FLIPY, 1);
        if (src.sx != 1.f || mul != 1.f) o.kv(K_SCALEX, src.sx * mul);
        if (src.sy != 1.f || mul != 1.f) o.kv(K_SCALEY, src.sy * mul);
    };

    // ---------------- 1) colour triggers (always first, never truncated away)
    {
        float tx = minXw - 120.f;
        float ty = 15.f;
        auto trig = [&](int channel, RGBA c) {
            Obj o(899, tx, ty);
            o.kvi(K_EDITOR_LAYER, opt.editorLayer).kvi(7, c.r).kvi(8, c.g).kvi(9, c.b).kv(10, 0.f)
                .kv(35, c.a).kvi(23, channel).kvi(36, 1);
            sink.add(o.done());
            ++res.triggers;
            ty += 30.f;
        };
        trig(ch(sFill), st.fill);
        trig(ch(sDetail), st.detail);
        trig(ch(sGlow), st.glow);
        trig(ch(sAccent), st.accent);
        trig(ch(sEmber), st.ember);
        trig(ch(sMountain), st.mountain);
        trig(ch(sHazard), st.hazard);
        trig(ch(sHazardGlow), st.hazardGlow);
        if (st.background) trig(1000, *st.background);  // BG channel
        if (st.ground) trig(1001, *st.ground);          // G channel
    }

    std::vector<bool> replaced(a.objects.size(), false);
    bool glowOn = opt.useGlow && st.glowEnabled;

    // ---------------- 2) fill copies of blocks/slopes (replacement visuals)
    for (size_t i = 0; i < a.objects.size(); ++i) {
        auto const& o = a.objects[i];
        if (o.kind == Kind::Hazard) continue;
        Obj ob(o.id, o.x, o.y);
        transform(ob, o, 1.f);
        decorate(ob, ch(sFill), ch(sDetail), opt.zFill, 1);
        if (!sink.add(ob.done())) break;
        replaced[i] = true;
        ++res.fills;
    }
    // ---------------- 3) hazard copies
    for (size_t i = 0; i < a.objects.size(); ++i) {
        auto const& o = a.objects[i];
        if (o.kind != Kind::Hazard) continue;
        Obj ob(o.id, o.x, o.y);
        transform(ob, o, 1.f);
        decorate(ob, ch(sHazard), ch(sHazard), opt.zHazard, 1);
        if (!sink.add(ob.done())) break;
        replaced[i] = true;
        ++res.fills;
    }

    // ---------------- 4) crust strips on open tops (merged per horizontal run)
    if (st.crustEnabled) {
        std::map<int, std::set<int>> openTop;
        for (auto const& o : a.objects) {
            if (o.kind != Kind::Block) continue;
            int gx = int(std::floor(o.x / kCell)), gy = int(std::floor(o.y / kCell));
            if (!a.isSolid(gx, gy + 1)) openTop[gy].insert(gx);
        }
        for (auto const& [gy, xs] : openTop) {
            int start = 0, prev = 0;
            bool open = false;
            auto flush = [&] {
                if (!open) return;
                float w = float(prev - start + 1);
                float cx = float(start + prev + 1) * kCell * 0.5f;
                float cy = float(gy + 1) * kCell - st.crustThickness * kCell * 0.5f;
                Obj ob(1, cx, cy);
                ob.kv(K_SCALEX, w).kv(K_SCALEY, st.crustThickness);
                decorate(ob, ch(sAccent), ch(sAccent), opt.zCrust, 2);
                if (sink.add(ob.done())) ++res.crust;
                open = false;
            };
            for (int x : xs) {
                if (!open) { start = prev = x; open = true; }
                else if (x == prev + 1) prev = x;
                else { flush(); start = prev = x; }
            }
            flush();
        }
    }

    // ---------------- 5) glow halos (behind fill, controlled by zGlow)
    if (glowOn) {
        for (size_t i = 0; i < a.objects.size(); ++i) {
            if (!replaced[i]) continue;
            auto const& o = a.objects[i];
            bool hz = o.kind == Kind::Hazard;
            Obj ob(o.id, o.x, o.y);
            transform(ob, o, st.glowScale);
            int c = hz ? ch(sHazardGlow) : ch(sGlow);
            decorate(ob, c, c, hz ? opt.zHazardGlow : opt.zGlow, 0);
            if (!sink.add(ob.done())) break;
            ++res.glows;
        }
    }

    // ---------------- 6) decorative spikes on top / underside of blocks
    if (st.topSpikeDensity > 0.f || st.hangDensity > 0.f) {
        for (auto const& o : a.objects) {
            if (o.kind != Kind::Block) continue;
            int gx = int(std::floor(o.x / kCell)), gy = int(std::floor(o.y / kCell));
            if (!a.isSolid(gx, gy + 1) && !a.isHazard(gx, gy + 1) && chance(st.topSpikeDensity)) {
                float s = rnd(st.topSpikeMin, st.topSpikeMax);
                Obj ob(8, o.x + rnd(-6.f, 6.f), float(gy + 1) * kCell + 15.f * s - 2.f);
                ob.kv(K_SCALEX, s).kv(K_SCALEY, s);
                decorate(ob, ch(sAccent), ch(sAccent), opt.zCrust, 3);
                if (!sink.add(ob.done())) break;
                ++res.spikes;
            }
            if (!a.isSolid(gx, gy - 1) && !a.isHazard(gx, gy - 1) && chance(st.hangDensity)) {
                float s = rnd(st.hangMin, st.hangMax);
                Obj ob(8, o.x + rnd(-6.f, 6.f), float(gy) * kCell - 15.f * s + 2.f);
                ob.kv(K_ROT, 180.f).kv(K_SCALEX, s).kv(K_SCALEY, s);
                decorate(ob, ch(sAccent), ch(sAccent), opt.zCrust, 3);
                if (!sink.add(ob.done())) break;
                ++res.spikes;
            }
        }
    }

    // ---------------- 7) background mountains (big no-touch triangles, far layer)
    if (st.mountainCount > 0) {
        float span = std::max(300.f, a.maxX - a.minX + 120.f);
        for (int i = 0; i < st.mountainCount; ++i) {
            float s = rnd(st.mountainMin, st.mountainMax);
            float x = minXw + (float(i) + 0.5f) * span / float(st.mountainCount) + rnd(-40.f, 40.f);
            float y = baseY + 15.f * s - 40.f;
            Obj ob(8, x, y);
            ob.kv(K_SCALEX, s * rnd(1.0f, 1.6f)).kv(K_SCALEY, s);
            decorate(ob, ch(sMountain), ch(sMountain), opt.zMountain, i % 3);
            if (!sink.add(ob.done())) break;
            ++res.mountains;
        }
    }

    // ---------------- 8) floating particles / embers
    for (int i = 0; i < st.emberCount; ++i) {
        float s = rnd(st.emberMin, st.emberMax);
        Obj ob(1, rnd(minXw, a.maxX + 60.f), rnd(baseY + 20.f, a.maxY + 150.f));
        ob.kv(K_ROT, rnd(0.f, 90.f)).kv(K_SCALEX, s).kv(K_SCALEY, s);
        decorate(ob, ch(sEmber), ch(sEmber), opt.zEmber, 4);
        if (!sink.add(ob.done())) break;
        ++res.embers;
    }

    // ---------------- 9) explicit AI placed extras (only whitelisted ids)
    for (auto const& e : st.extras) {
        if (std::find(opt.allowedExtraIds.begin(), opt.allowedExtraIds.end(), e.id) == opt.allowedExtraIds.end())
            continue;
        Obj ob(e.id, e.gx * kCell + 15.f, e.gy * kCell + 15.f);
        if (e.rot != 0.f) ob.kv(K_ROT, e.rot);
        if (e.scale != 1.f) ob.kv(K_SCALEX, e.scale).kv(K_SCALEY, e.scale);
        int c = channelByName(e.color);
        decorate(ob, c, c, zLayerFromName(e.layer, opt.zCrust), 5);
        if (!sink.add(ob.done())) break;
        ++res.extras;
    }

    // ---------------- hide originals only where a replacement exists
    if (opt.hideOriginals)
        for (size_t i = 0; i < replaced.size(); ++i)
            if (replaced[i]) res.hideIndices.push_back(i);

    return res;
}

} // namespace autodeco
