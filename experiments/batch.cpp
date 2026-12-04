// Paired timing benchmark behind the runtime table (results in experiments/batch.csv).
// For each Boston subset: one shared matrix, one discarded warm-up batch per method,
// then 12 measured pairs of 20,000 complete tours with alternating method order.
// Run from the repository root:  build/batch > build/batch.csv
#include "app.hpp"
#include "distance.hpp"
#include "location.hpp"
#include "nearest_neighbor.hpp"
#include "two_opt.hpp"

#include <iomanip>
#include <iostream>
#include <string>

int main() {
    using namespace route;
    constexpr int calls = 20000;     // tours per batch
    constexpr int repeats = 12;      // measured pairs; trial 0 is the warm-up
    constexpr std::size_t depot = 0; // West End (ID 1) is the first row of every subset
    volatile std::size_t checksum = 0;  // uses every tour so the compiler cannot skip the work
    std::cout << "sites,trial,method,calls,total_ms,mean_us,km\n";
    for (int n : {5, 10, 20, 26}) {
        const auto input = "data/boston-" + std::to_string(n) + ".csv";
        const auto loc = loadLocations(input.c_str());
        const auto matrix = buildDistanceMatrix(loc);
        if (loc.front().id != 1) return 1;
        for (int trial = 0; trial <= repeats; ++trial) {
            for (int slot = 0; slot < 2; ++slot) {
                const bool improve = (trial + slot) % 2 != 0;  // alternate which method runs first
                const auto start = Clock::now();
                for (int i = 0; i < calls; ++i) {
                    auto tour = nearestNeighbor(loc, matrix, depot);
                    if (improve) twoOpt(tour, matrix);
                    checksum += tour[1];
                }
                const auto us = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
                const auto check = runMethod(improve, loc, matrix, depot);  // validates the tour
                if (trial) std::cout << n << ',' << trial << ',' << check.method << ',' << calls
                                     << ',' << std::setprecision(12) << us / 1000 << ',' << us / calls
                                     << ',' << check.km << '\n';
            }
        }
    }
    return checksum == 0;
}
