#include "Analyzer.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <sstream>
#include <tuple>

namespace autodeco {

static int cellOf(float v) { return int(std::floor(v / kCell)); }

Analysis analyze(std::vector<RawObject> objects) {
    Analysis a;
    a.objects = std::move(objects);
    bool first = true;
    for (auto const& o : a.objects) {
        int gx = cellOf(o.x), gy = cellOf(o.y);
        switch (o.kind) {
            case Kind::Block:
                ++a.blocks;
                a.solid.insert(cellKey(gx, gy));
                a.blockCells.insert(cellKey(gx, gy));
                break;
            case Kind::Slope:
                ++a.slopes;
                a.solid.insert(cellKey(gx, gy));
                break;
            case Kind::Hazard:
                ++a.hazards;
                a.hazardCells.insert(cellKey(gx, gy));
                break;
        }
        if (first) { a.minX = a.maxX = o.x; a.minY = a.maxY = o.y; first = false; }
        else {
            a.minX = std::min(a.minX, o.x); a.maxX = std::max(a.maxX, o.x);
            a.minY = std::min(a.minY, o.y); a.maxY = std::max(a.maxY, o.y);
        }
    }
    return a;
}

namespace {
struct Coarse {
    std::map<int, std::set<int>> rows;               // gy -> set gx
    std::set<std::tuple<int, int, int>> hazards;     // gx, gy, rot
    std::set<std::pair<int, int>> slopes;
    size_t entries = 0;
};

Coarse build(Analysis const& a, int f) {
    Coarse c;
    auto div = [f](float v) { return int(std::floor(v / (kCell * f))); };
    for (auto const& o : a.objects) {
        int gx = div(o.x), gy = div(o.y);
        if (o.kind == Kind::Block) c.rows[gy].insert(gx);
        else if (o.kind == Kind::Slope) c.slopes.insert({gx, gy});
        else {
            int rot = int(std::lround(o.rot / 90.f)) * 90;
            rot = ((rot % 360) + 360) % 360;
            c.hazards.insert({gx, gy, rot});
        }
    }
    for (auto const& [gy, xs] : c.rows) {
        int prev = 0x7fffffff;
        for (int x : xs) { if (x != prev + 1) ++c.entries; prev = x; }
    }
    c.entries += c.hazards.size() + c.slopes.size();
    return c;
}
} // namespace

std::string summarizeForAI(Analysis const& a, size_t maxEntries) {
    int f = 1;
    Coarse c = build(a, f);
    while (c.entries > maxEntries && f < 16) { ++f; c = build(a, f); }

    std::ostringstream o;
    auto cellMin = [&](float v) { return int(std::floor(v / (kCell * f))); };
    o << "{\"cell_scale\":" << f
      << ",\"note\":\"coordinates are grid cells; 1 cell = " << (30 * f) << " game units; y grows upward\""
      << ",\"bounds\":{\"x0\":" << cellMin(a.minX) << ",\"x1\":" << cellMin(a.maxX)
      << ",\"y0\":" << cellMin(a.minY) << ",\"y1\":" << cellMin(a.maxY) << "}"
      << ",\"counts\":{\"blocks\":" << a.blocks << ",\"slopes\":" << a.slopes << ",\"hazards\":" << a.hazards << "}"
      << ",\"block_runs\":[";
    bool firstEntry = true;
    for (auto const& [gy, xs] : c.rows) {
        int start = 0, prev = 0;
        bool open = false;
        auto flush = [&] {
            if (!open) return;
            if (!firstEntry) o << ',';
            firstEntry = false;
            o << '[' << gy << ',' << start << ',' << prev << ']';
        };
        for (int x : xs) {
            if (!open) { start = prev = x; open = true; }
            else if (x == prev + 1) prev = x;
            else { flush(); start = prev = x; }
        }
        flush();
    }
    o << "],\"hazards\":[";
    firstEntry = true;
    for (auto const& [x, y, r] : c.hazards) {
        if (!firstEntry) o << ',';
        firstEntry = false;
        o << '[' << x << ',' << y << ',' << r << ']';
    }
    o << "],\"slopes\":[";
    firstEntry = true;
    for (auto const& [x, y] : c.slopes) {
        if (!firstEntry) o << ',';
        firstEntry = false;
        o << '[' << x << ',' << y << ']';
    }
    o << "]}";
    return o.str();
}

std::string describeStats(Analysis const& a) {
    std::ostringstream o;
    if (a.empty()) { o << "No blocks / spikes found."; return o.str(); }
    int lenCells = int((a.maxX - a.minX) / kCell) + 1;
    int hCells = int((a.maxY - a.minY) / kCell) + 1;
    o << "Blocks: " << a.blocks << "\nSlopes: " << a.slopes << "\nSpikes/hazards: " << a.hazards
      << "\nLength: " << lenCells << " cells\nHeight: " << hCells << " cells";
    return o.str();
}

} // namespace autodeco
