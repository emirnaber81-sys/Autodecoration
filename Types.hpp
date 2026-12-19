#pragma once
#include <string>
#include <vector>
#include <unordered_set>
#include <optional>
#include <cstdint>

namespace autodeco {

constexpr float kCell = 30.f; // one editor grid cell in game units

enum class Kind { Block, Slope, Hazard };

/// A gameplay object read from the editor (positions in game units).
struct RawObject {
    int id = 0;
    float x = 0, y = 0;
    float rot = 0;           // degrees
    float sx = 1, sy = 1;    // scale
    bool flipX = false, flipY = false;
    Kind kind = Kind::Block;
};

struct RGBA {
    int r = 255, g = 255, b = 255;
    float a = 1.f;
};

inline int64_t cellKey(int gx, int gy) {
    return (int64_t(gx) + 100000) * 1000003LL + (int64_t(gy) + 100000);
}

struct Analysis {
    std::vector<RawObject> objects;           // blocks + slopes + hazards only
    std::unordered_set<int64_t> solid;        // occupied cells (blocks + slopes)
    std::unordered_set<int64_t> blockCells;   // pure block cells
    std::unordered_set<int64_t> hazardCells;
    int blocks = 0, slopes = 0, hazards = 0;
    float minX = 0, maxX = 0, minY = 0, maxY = 0; // object centre bounds
    bool empty() const { return objects.empty(); }
    bool isSolid(int gx, int gy) const { return solid.count(cellKey(gx, gy)) > 0; }
    bool isHazard(int gx, int gy) const { return hazardCells.count(cellKey(gx, gy)) > 0; }
};

struct ExtraObject {
    int id = 1;
    float gx = 0, gy = 0;   // grid coordinates (cells)
    float scale = 1, rot = 0;
    std::string color = "accent";
    std::string layer = "B1";
};

/// Visual style requested from the AI (or built from an offline preset).
struct Style {
    std::string theme = "custom";
    std::optional<RGBA> background, ground;
    RGBA fill{40, 40, 50, 1.f}, detail{90, 90, 110, 1.f}, glow{255, 255, 255, 0.5f},
        accent{255, 200, 80, 1.f}, ember{255, 200, 80, 1.f}, mountain{30, 30, 40, 1.f},
        hazard{255, 80, 80, 1.f}, hazardGlow{255, 120, 80, 0.6f};

    bool glowEnabled = true;
    float glowScale = 1.15f;
    bool crustEnabled = true;
    float crustThickness = 0.2f;
    float topSpikeDensity = 0.f, topSpikeMin = 0.3f, topSpikeMax = 0.6f;
    float hangDensity = 0.2f, hangMin = 0.4f, hangMax = 1.0f;
    int emberCount = 60;
    float emberMin = 0.08f, emberMax = 0.3f;
    int mountainCount = 8;
    float mountainMin = 3.f, mountainMax = 7.f;
    std::vector<ExtraObject> extras;
};

} // namespace autodeco
