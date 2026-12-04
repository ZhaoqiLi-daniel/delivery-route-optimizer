// Delivery Route Optimizer: command-line entry point.
//
//   route_optimizer <locations.csv> <depot-id> [nn|opt|compare|menu] [results.csv]
//
// Without a mode the program prints the Iteration 3 Nearest Neighbor output.
// Exit code 0 on success, 1 on any input or output error (message on stderr).
#include "app.hpp"
#include "distance.hpp"
#include "location.hpp"
#include "nearest_neighbor.hpp"
#include "route.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char** argv) {
    using namespace route;
    if (argc < 3 || argc > 5) {
        std::cerr << "Usage: route_optimizer <locations.csv> <depot-id> [nn|opt|compare|menu] [results.csv]\n";
        return 1;
    }

    try {
        if (argc == 5 && trim(argv[4]).empty()) {
            throw std::runtime_error("Output CSV path is empty.");
        }
        int depotId = 0;
        if (!parseId(argv[2], depotId)) {
            throw std::runtime_error("Depot ID must be a non-negative integer.");
        }
        const auto locations = loadLocations(argv[1]);
        const auto depotRecord = std::find_if(locations.begin(), locations.end(),
            [depotId](const Location& location) { return location.id == depotId; });
        if (depotRecord == locations.end()) {
            throw std::runtime_error("Depot ID " + std::to_string(depotId) + " was not found.");
        }
        const auto depot = static_cast<std::size_t>(depotRecord - locations.begin());
        const auto started = Clock::now();
        const auto matrix = buildDistanceMatrix(locations);
        const auto matrixUs = std::chrono::duration<double, std::micro>(Clock::now() - started).count();
        if (argc > 3) {
            return runMode(argv[3], argc == 5 ? argv[4] : "", argv[1],
                           locations, matrix, depot, matrixUs);
        }

        // Legacy Iteration 3 output: Nearest Neighbor only, 4 decimals.
        const auto tour = nearestNeighbor(locations, matrix, depot);
        if (!validateRoute(tour, locations.size(), depot)) {
            throw std::runtime_error("Generated route failed validation.");
        }
        std::cout << "Nearest Neighbor route\n"
                  << "Depot: " << depotId << "\n"
                  << "Delivery stops: " << locations.size() - 1 << "\n"
                  << "Route: ";
        for (std::size_t i = 0; i < tour.size(); ++i) {
            if (i > 0) {
                std::cout << " -> ";
            }
            std::cout << locations[tour[i]].id;
        }
        std::cout << "\nTotal distance: " << std::fixed << std::setprecision(4)
                  << routeDistance(tour, matrix, locations.size()) << " km\n";
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
