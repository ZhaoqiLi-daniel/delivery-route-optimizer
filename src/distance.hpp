// Great-circle distances and the shared distance matrix.
#pragma once

#include "location.hpp"

#include <vector>

namespace route {

// Haversine great-circle distance between two locations, in kilometres,
// on a sphere of radius kEarthRadiusKm. O(1).
double haversineKm(const Location& from, const Location& to);

// Builds the symmetric n x n matrix in one flat vector, row-major:
// the distance from site i to site j is matrix[i * n + j], and the diagonal is 0.
// Each unordered pair is computed once. Time and space Theta(n^2); 8 * n^2 bytes.
std::vector<double> buildDistanceMatrix(const std::vector<Location>& locations);

}  // namespace route
