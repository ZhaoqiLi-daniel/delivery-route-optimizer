#include "nearest_neighbor.hpp"

namespace route {

Route nearestNeighbor(const std::vector<Location>& locations,
                      const std::vector<double>& matrix, std::size_t depot) {
    const std::size_t n = locations.size();
    std::vector<bool> visited(n, false);
    Route tour;
    tour.reserve(n + 1);
    tour.push_back(depot);
    visited[depot] = true;
    std::size_t current = depot;

    while (tour.size() < n) {
        std::size_t best = n;  // n means "no candidate yet"
        double bestDistance = 0.0;
        for (std::size_t candidate = 0; candidate < n; ++candidate) {
            if (visited[candidate]) {
                continue;
            }
            const double distance = matrix[current * n + candidate];
            if (best == n || distance < bestDistance ||
                (distance == bestDistance && locations[candidate].id < locations[best].id)) {
                best = candidate;
                bestDistance = distance;
            }
        }
        tour.push_back(best);
        visited[best] = true;
        current = best;
    }
    tour.push_back(depot);
    return tour;
}

}  // namespace route
