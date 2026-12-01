#pragma once
#include <cstddef>
#include <vector>
#include <utility>

struct SearchStats {
    int scans = 0;
    int moves = 0;
};

// Symmetric distances cancel on reversed internal edges.
inline SearchStats twoOpt(std::vector<std::size_t>& route, const std::vector<double>& matrix) {
    const std::size_t n = route.size() - 1;
    SearchStats stats;
    while (n >= 4 && stats.scans < 100) {
        ++stats.scans;
        double bestGain = 1e-12; // km, numerical tolerance
        std::size_t left = 0, right = 0;
        for (std::size_t i = 1; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                if (i == 1 && j == n - 1) continue; // adjacent at depot
                const auto a = route[i-1], b = route[i], c = route[j], d = route[j+1];
                const double gain = (matrix[a*n+b] + matrix[c*n+d])
                                  - (matrix[a*n+c] + matrix[b*n+d]);
                if (gain > bestGain) {
                    bestGain = gain;
                    left = i;
                    right = j;
                }
            }
        }
        if (left == 0) break;
        while (left < right) std::swap(route[left++], route[right--]);
        ++stats.moves;
    }
    return stats;
}
