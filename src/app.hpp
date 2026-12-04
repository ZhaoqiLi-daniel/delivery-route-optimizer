// Timing, comparison, CSV export and the text menu.
#pragma once

#include "location.hpp"
#include "route.hpp"
#include "two_opt.hpp"

#include <chrono>
#include <string>
#include <vector>

namespace route {

using Clock = std::chrono::steady_clock;

// Outcome of one method on one input.
struct Result {
    std::string method;   // "NN" or "NN+2-opt"
    Route route;          // validated closed tour (site indices)
    double km;            // tour length
    double runtimeUs;     // construction time; for NN+2-opt it includes the NN step
    SearchStats stats;    // zero for plain NN
};

// Builds the NN tour and, if `improve`, refines it with 2-opt. Only construction is
// timed (no I/O, matrix building or validation). Throws if the tour fails validation.
// Time Theta(n^2) for NN, Theta(p * n^2) for NN+2-opt with p scans.
Result runMethod(bool improve, const std::vector<Location>& locations,
                 const std::vector<double>& matrix, std::size_t depot);

// Visit order as location IDs, e.g. "1 -> 5 -> 4 -> 1".
std::string formatRoute(const Result& result, const std::vector<Location>& locations);

// Percent saved by the second result relative to the first, with 6 decimals,
// or "N/A" unless exactly two results exist and the first has a non-zero length.
std::string reduction(const std::vector<Result>& results);

// Writes one CSV row per result (see README for the columns). Refuses to overwrite
// the input file. Throws std::runtime_error if the file cannot be opened or written.
void saveResults(const std::string& path, const std::string& input,
                 const std::vector<Location>& locations, std::size_t depot,
                 double matrixUs, const std::vector<Result>& results);

// Runs one batch mode ("nn", "opt" or "compare") or the interactive "menu".
// In batch mode a non-empty `output` path saves the results; the menu asks for a
// path when option 4 is chosen. Throws std::runtime_error for an unknown mode.
int runMode(std::string mode, const std::string& output, const std::string& input,
            const std::vector<Location>& locations, const std::vector<double>& matrix,
            std::size_t depot, double matrixUs);

}  // namespace route
