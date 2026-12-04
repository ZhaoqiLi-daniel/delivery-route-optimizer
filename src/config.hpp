// Project-wide parameters, kept in one place so experiments and tests agree.
#pragma once

#include <cstddef>

namespace route {

// Largest accepted input. The dense distance matrix needs 8 * n^2 bytes,
// so 2,000 sites use 32 MB. Checked before the matrix is allocated.
inline constexpr std::size_t kMaxLocations = 2000;

// Mean Earth radius used by the Haversine formula, in kilometres.
inline constexpr double kEarthRadiusKm = 6371.0;

// 2-opt stops after this many full scans even if improving moves remain
// (stopping rule fixed in the Iteration 2 proposal).
inline constexpr int kMaxTwoOptScans = 100;

// A 2-opt move must shorten the tour by more than this many kilometres.
// Smaller "gains" are floating-point rounding, not real improvements.
inline constexpr double kMinGainKm = 1e-12;

}  // namespace route
