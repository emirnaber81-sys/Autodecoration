#pragma once
#include "Types.hpp"
#include <string>

namespace autodeco {

/// Builds the occupancy grid / counts / bounds from raw editor objects.
Analysis analyze(std::vector<RawObject> objects);

/// Compact JSON summary sent to the AI. Coarsens the grid until it fits `maxEntries`.
std::string summarizeForAI(Analysis const& a, size_t maxEntries = 600);

/// Short human readable stats for the in-game screen.
std::string describeStats(Analysis const& a);

} // namespace autodeco
