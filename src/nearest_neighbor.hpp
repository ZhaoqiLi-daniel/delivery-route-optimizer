// Greedy construction of the baseline tour.
#pragma once

#include "location.hpp"
#include "route.hpp"

#include <vector>

namespace route {

// Nearest Neighbor: start at `depot`, repeatedly move to the closest unvisited
// site, and finally return to the depot. Exact distance ties go to the smaller
// location ID, so the tour does not depend on the row order of the CSV.
//   locations: the n sites (IDs are used only to break ties)
//   matrix:    n x n row-major distances in km
//   depot:     index of the start and end site, 0 <= depot < n
// Returns a closed tour of n + 1 indices.
// Time Theta(n^2) in the best and worst case: every one of the n - 1 steps scans
// all n candidates. Extra space Theta(n) for the visit flags and the tour.
Route nearestNeighbor(const std::vector<Location>& locations,
                      const std::vector<double>& matrix, std::size_t depot);

}  // namespace route
