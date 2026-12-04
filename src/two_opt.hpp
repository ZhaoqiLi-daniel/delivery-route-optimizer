// Best-improvement 2-opt refinement of a closed tour with a fixed depot.
#pragma once

#include "route.hpp"

#include <vector>

namespace route {

struct SearchStats {
    int scans = 0;  // full passes over all edge pairs
    int moves = 0;  // improving exchanges applied
};

// Improves `tour` in place. Each scan evaluates every pair of non-adjacent tour
// edges (a,b) and (c,d), with gain = D[a,b] + D[c,d] - D[a,c] - D[b,d], and applies
// the single best exchange by reversing the segment b..c. Positions 0 and n (the
// depot) never move. Stops after a scan with no gain above kMinGainKm (a 2-opt
// local optimum) or after kMaxTwoOptScans scans. Tours with fewer than 4 sites
// have no eligible pair and are returned unchanged with zero scans.
// Time: a scan checks n(n-3)/2 pairs at O(1) each (the reversed segment keeps its
// internal edge lengths because D is symmetric) plus an O(n) reversal, so Theta(n^2)
// per scan and Theta(p * n^2) for p scans, 1 <= p <= kMaxTwoOptScans. Extra space O(1).
SearchStats twoOpt(Route& tour, const std::vector<double>& matrix);

}  // namespace route
