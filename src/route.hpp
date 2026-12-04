// A tour is a vector of site indices (not IDs) that starts and ends at the depot.
// For n sites it holds n + 1 entries: route[0] == route[n] == depot.
#pragma once

#include <cstddef>
#include <vector>

namespace route {

using Route = std::vector<std::size_t>;

// True if `tour` has n + 1 entries, starts and ends at `depot`, and its first
// n entries visit every index 0..n-1 exactly once. Time Theta(n), space Theta(n).
bool validateRoute(const Route& tour, std::size_t n, std::size_t depot);

// Sum of consecutive legs, including the return leg to the depot, in km.
// `matrix` is the n x n row-major distance matrix. Time Theta(n).
double routeDistance(const Route& tour, const std::vector<double>& matrix, std::size_t n);

}  // namespace route
