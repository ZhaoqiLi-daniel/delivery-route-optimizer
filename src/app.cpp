#include "app.hpp"

#include "config.hpp"
#include "nearest_neighbor.hpp"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace route {

Result runMethod(bool improve, const std::vector<Location>& locations,
                 const std::vector<double>& matrix, std::size_t depot) {
    const auto start = Clock::now();
    auto tour = nearestNeighbor(locations, matrix, depot);
    SearchStats stats;
    if (improve) stats = twoOpt(tour, matrix);
    const double elapsed = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
    if (!validateRoute(tour, locations.size(), depot))
        throw std::runtime_error("Generated route failed validation.");
    const double km = routeDistance(tour, matrix, locations.size());
    return {improve ? "NN+2-opt" : "NN", std::move(tour), km, elapsed, stats};
}

std::string formatRoute(const Result& result, const std::vector<Location>& locations) {
    std::ostringstream out;
    for (std::size_t i = 0; i < result.route.size(); ++i) {
        if (i) out << " -> ";
        out << locations[result.route[i]].id;
    }
    return out.str();
}

std::string reduction(const std::vector<Result>& results) {
    if (results.size() != 2 || results.front().km == 0) return "N/A";
    std::ostringstream out;
    out << std::fixed << std::setprecision(6)
        << 100 * (results.front().km - results.back().km) / results.front().km;
    return out.str();
}

namespace {

// Quotes a CSV field and doubles any embedded quote characters.
std::string csvField(const std::string& s) {
    std::string quoted = "\"";
    for (char c : s) {
        if (c == '"') quoted += '"';
        quoted += c;
    }
    return quoted + '"';
}

constexpr int kCsvPrecision = 15;   // significant digits written for km and times
constexpr int kConsolePrecision = 6;

}  // namespace

void saveResults(const std::string& path, const std::string& input,
                 const std::vector<Location>& locations, std::size_t depot,
                 double matrixUs, const std::vector<Result>& results) {
    if (std::filesystem::exists(path) && std::filesystem::equivalent(path, input))
        throw std::runtime_error("Select an output path different from the input.");
    std::ofstream file(path);
    if (!file) throw std::runtime_error("Cannot open results file.");
    const std::size_t n = locations.size();
    file << "dataset,n,depot,method,km,runtime_us,matrix_us,matrix_bytes,scan_limit,scans,moves,reduction_pct,route\n";
    for (const auto& r : results) {
        file << std::setprecision(kCsvPrecision) << csvField(input) << ',' << n << ','
             << locations[depot].id << ',' << r.method << ',' << r.km << ',' << r.runtimeUs
             << ',' << matrixUs << ',' << n * n * sizeof(double) << ',' << kMaxTwoOptScans
             << ',' << r.stats.scans << ',' << r.stats.moves << ','
             << (r.method == "NN" ? "N/A" : reduction(results))
             << ',' << csvField(formatRoute(r, locations)) << '\n';
    }
    file.close();
    if (!file) throw std::runtime_error("Could not finish writing results.");
}

int runMode(std::string mode, const std::string& output, const std::string& input,
            const std::vector<Location>& locations, const std::vector<double>& matrix,
            std::size_t depot, double matrixUs) {
    const bool menu = mode == "menu";
    std::vector<Result> results;
    do {
        if (menu) {
            std::cout << "1 Nearest Neighbor | 2 NN + 2-opt | 3 Compare | 4 Save CSV | 0 Exit\n> ";
            std::string choice;
            if (!std::getline(std::cin, choice) || trim(choice) == "0") break;
            if (trim(choice) == "4") {
                if (results.empty()) { std::cout << "Run a method first.\n"; continue; }
                std::string path = output;
                if (path.empty()) {
                    std::cout << "Output CSV path: ";
                    if (!std::getline(std::cin, path)) break;
                }
                // A failed save is reported and the session continues.
                try { saveResults(path, input, locations, depot, matrixUs, results); std::cout << "Saved.\n"; }
                catch (const std::exception& e) { std::cout << e.what() << '\n'; }
                continue;
            }
            if (trim(choice) == "1") mode = "nn";
            else if (trim(choice) == "2") mode = "opt";
            else if (trim(choice) == "3") mode = "compare";
            else { std::cout << "Invalid selection.\n"; continue; }
        }
        if (mode != "nn" && mode != "opt" && mode != "compare")
            throw std::runtime_error("Unknown method.");
        results.clear();
        if (mode != "opt") results.push_back(runMethod(false, locations, matrix, depot));
        if (mode != "nn") results.push_back(runMethod(true, locations, matrix, depot));
        for (const auto& r : results)
            std::cout << r.method << " | depot " << locations[depot].id << " | " << locations.size() - 1
                      << " stops | " << std::fixed << std::setprecision(kConsolePrecision) << r.km
                      << " km | " << r.runtimeUs << " us\nRoute: " << formatRoute(r, locations) << '\n';
        if (mode == "compare") std::cout << "Reduction (%): " << reduction(results) << '\n';
        if (!menu && !output.empty()) saveResults(output, input, locations, depot, matrixUs, results);
    } while (menu);
    return 0;
}

}  // namespace route
