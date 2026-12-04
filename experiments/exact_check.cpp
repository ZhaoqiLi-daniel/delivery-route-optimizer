// Exact optimum by the Held-Karp dynamic program, used only to validate the
// heuristics on small inputs (results in experiments/exact.csv).
// Run from the repository root:  build/exact_check > build/exact.csv
#include "app.hpp"
#include "distance.hpp"
#include "location.hpp"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

// Shortest closed tour through all n sites that starts and ends at site 0.
// best[S][j] = length of the shortest path that leaves site 0, visits exactly the
// sites in subset S of {1..n-1}, and ends at j in S. Time Theta(2^n * n^2),
// space Theta(2^n * n): about 80 MB at n = 20, so n = 26 is out of reach here.
double heldKarp(const std::vector<double>& d, std::size_t n) {
    if (n == 1) return 0.0;
    const std::size_t full = std::size_t{1} << (n - 1);
    const std::size_t k = n - 1;
    const double inf = std::numeric_limits<double>::infinity();
    std::vector<double> best(full * k, inf);
    for (std::size_t j = 1; j < n; ++j) best[(std::size_t{1} << (j - 1)) * k + (j - 1)] = d[j];
    for (std::size_t mask = 1; mask < full; ++mask)
        for (std::size_t last = 1; last < n; ++last) {
            const double here = best[mask * k + (last - 1)];
            if (!(mask & (std::size_t{1} << (last - 1))) || here == inf) continue;
            for (std::size_t next = 1; next < n; ++next) {
                const std::size_t bit = std::size_t{1} << (next - 1);
                if (mask & bit) continue;
                double& slot = best[(mask | bit) * k + (next - 1)];
                slot = std::min(slot, here + d[last * n + next]);
            }
        }
    double answer = inf;
    for (std::size_t last = 1; last < n; ++last)
        answer = std::min(answer, best[(full - 1) * k + (last - 1)] + d[last * n]);
    return answer;
}

}  // namespace

int main() {
    using namespace route;
    std::cout << "sites,optimal_km,nn_km,opt_km,nn_gap_pct,opt_gap_pct\n"
              << std::fixed << std::setprecision(6);
    for (int sites : {5, 10, 20}) {
        const auto input = "data/boston-" + std::to_string(sites) + ".csv";
        const auto loc = loadLocations(input.c_str());
        const auto matrix = buildDistanceMatrix(loc);
        if (loc.front().id != 1) return 1;  // depot West End must be row 0
        const double exact = heldKarp(matrix, loc.size());
        const auto nn = runMethod(false, loc, matrix, 0);
        const auto opt = runMethod(true, loc, matrix, 0);
        std::cout << sites << ',' << exact << ',' << nn.km << ',' << opt.km << ','
                  << 100 * (nn.km - exact) / exact << ',' << 100 * (opt.km - exact) / exact << '\n';
    }
    return 0;
}
