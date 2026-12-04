#include "route.hpp"

namespace route {

bool validateRoute(const Route& tour, std::size_t n, std::size_t depot) {
    if (tour.size() != n + 1 || tour.front() != depot || tour.back() != depot) {
        return false;
    }
    std::vector<bool> seen(n, false);
    for (std::size_t i = 0; i < n; ++i) {
        const auto stop = tour[i];
        if (stop >= n || seen[stop]) {
            return false;
        }
        seen[stop] = true;
    }
    return true;
}

double routeDistance(const Route& tour, const std::vector<double>& matrix, std::size_t n) {
    double total = 0.0;
    for (std::size_t i = 1; i < tour.size(); ++i) {
        total += matrix[tour[i - 1] * n + tour[i]];
    }
    return total;
}

}  // namespace route
