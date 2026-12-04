#include "distance.hpp"

#include "config.hpp"

#include <algorithm>
#include <cmath>

namespace route {

namespace {
constexpr double kDegreesToRadians = 3.14159265358979323846 / 180.0;
}

double haversineKm(const Location& from, const Location& to) {
    const double fromLat = from.latitude * kDegreesToRadians;
    const double toLat = to.latitude * kDegreesToRadians;
    const double halfLat = (toLat - fromLat) / 2.0;
    const double halfLon = (to.longitude - from.longitude) * kDegreesToRadians / 2.0;
    const double sinLat = std::sin(halfLat);
    const double sinLon = std::sin(halfLon);
    const double a = sinLat * sinLat +
                     std::cos(fromLat) * std::cos(toLat) * sinLon * sinLon;
    // Clamp guards asin against values a hair above 1 from rounding.
    return 2.0 * kEarthRadiusKm * std::asin(std::sqrt(std::clamp(a, 0.0, 1.0)));
}

std::vector<double> buildDistanceMatrix(const std::vector<Location>& locations) {
    const std::size_t n = locations.size();
    std::vector<double> matrix(n * n, 0.0);
    for (std::size_t from = 0; from < n; ++from) {
        for (std::size_t to = from + 1; to < n; ++to) {
            const double km = haversineKm(locations[from], locations[to]);
            matrix[from * n + to] = km;
            matrix[to * n + from] = km;
        }
    }
    return matrix;
}

}  // namespace route
