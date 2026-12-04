#include "two_opt.hpp"

#include "config.hpp"

#include <utility>

namespace route {

SearchStats twoOpt(Route& tour, const std::vector<double>& matrix) {
    SearchStats stats;
    if (tour.size() < 2) {
        return stats;
    }
    const std::size_t n = tour.size() - 1;  // number of sites; tour[n] is the depot again
    const auto& m = matrix;
    while (n >= 4 && stats.scans < kMaxTwoOptScans) {
        ++stats.scans;
        double bestGain = kMinGainKm;
        std::size_t left = 0, right = 0;  // left == 0 means "no improving move"
        for (std::size_t i = 1; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                if (i == 1 && j == n - 1) continue;  // both edges touch the depot: adjacent
                const auto a = tour[i - 1], b = tour[i], c = tour[j], d = tour[j + 1];
                // Replace edges (a,b) and (c,d) with (a,c) and (b,d).
                const double gain = (m[a * n + b] + m[c * n + d])
                                  - (m[a * n + c] + m[b * n + d]);
                if (gain > bestGain) {
                    bestGain = gain;
                    left = i;
                    right = j;
                }
            }
        }
        if (left == 0) break;  // 2-opt local optimum within the tolerance
        while (left < right) std::swap(tour[left++], tour[right--]);
        ++stats.moves;
    }
    return stats;
}

}  // namespace route
