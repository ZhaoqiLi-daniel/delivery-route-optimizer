// Unit tests for each module: normal, boundary and invalid cases.
// Build with the Makefile (make test) or CMake (ctest). Temporary CSVs go to the system temp folder.
#include "app.hpp"
#include "config.hpp"
#include "distance.hpp"
#include "location.hpp"
#include "nearest_neighbor.hpp"
#include "route.hpp"
#include "two_opt.hpp"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using namespace route;

namespace {

int failures = 0;
int checks = 0;

void check(bool ok, const std::string& what) {
    ++checks;
    if (!ok) {
        ++failures;
        std::cout << "  FAIL " << what << '\n';
    }
}

bool near(double a, double b, double tol = 1e-9) { return std::abs(a - b) <= tol; }

// One degree of arc on a sphere of radius kEarthRadiusKm.
const double kDegreeKm = kEarthRadiusKm * 3.14159265358979323846 / 180.0;

// Writes `text` to a temporary file and returns its path.
std::string tempCsv(const std::string& name, const std::string& text) {
    const std::string path =
        (std::filesystem::temp_directory_path() / ("route_unit_" + name + ".csv")).string();
    std::ofstream(path, std::ios::binary) << text;
    return path;
}

// Expects loadLocations to throw with exactly `message`.
void expectLoadError(const std::string& name, const std::string& text, const std::string& message) {
    const auto path = tempCsv(name, text);
    try {
        loadLocations(path.c_str());
        check(false, name + ": expected an error");
    } catch (const std::runtime_error& e) {
        check(e.what() == message, name + ": got \"" + e.what() + "\"");
    }
    std::remove(path.c_str());
}

std::vector<Location> equator(const std::vector<std::pair<int, double>>& idLon) {
    std::vector<Location> out;
    for (const auto& [id, lon] : idLon) out.push_back({id, 0.0, lon});
    return out;
}

// True if no non-adjacent edge pair of `tour` still has a gain above the tolerance.
bool isTwoOptOptimal(const Route& tour, const std::vector<double>& m) {
    const std::size_t n = tour.size() - 1;
    for (std::size_t i = 1; i < n; ++i)
        for (std::size_t j = i + 1; j < n; ++j) {
            if (i == 1 && j == n - 1) continue;
            const auto a = tour[i - 1], b = tour[i], c = tour[j], d = tour[j + 1];
            if (m[a * n + b] + m[c * n + d] - m[a * n + c] - m[b * n + d] > kMinGainKm) return false;
        }
    return true;
}

void testParsing() {
    int id = -1;
    check(parseId(" 42 ", id) && id == 42, "parseId trims spaces");
    check(parseId("0", id) && id == 0, "parseId accepts 0");
    check(!parseId("-1", id), "parseId rejects negative IDs");
    check(!parseId("4x", id), "parseId rejects trailing text");
    check(!parseId("", id), "parseId rejects an empty field");
    check(!parseId("99999999999", id), "parseId rejects values outside int");
    check(trim("\t a b \r\n") == "a b", "trim removes outer whitespace only");
}

void testLoader() {
    const auto ok = tempCsv("ok", "\xEF\xBB\xBFid,latitude,longitude\r\n7, 42.5 ,-71.1\r\n\r\n3,-90,180\r\n");
    const auto loc = loadLocations(ok.c_str());
    check(loc.size() == 2 && loc[0].id == 7 && near(loc[0].latitude, 42.5) && near(loc[1].longitude, 180),
          "loader accepts BOM, CRLF, spaces, blank lines and boundary coordinates");
    std::remove(ok.c_str());
    expectLoadError("header", "id,lat,lon\n1,0,0\n", "Expected CSV header id,latitude,longitude.");
    expectLoadError("fields", "id,latitude,longitude\n1,0\n", "Line 2: expected three fields.");
    expectLoadError("idtext", "id,latitude,longitude\nA,0,0\n", "Line 2: location ID must be a non-negative integer.");
    expectLoadError("lon", "id,latitude,longitude\n1,0,180.5\n", "Line 2: invalid latitude or longitude.");
    expectLoadError("nan", "id,latitude,longitude\n1,nan,0\n", "Line 2: invalid latitude or longitude.");
    expectLoadError("dup", "id,latitude,longitude\n1,0,0\n1,1,1\n", "Line 3: duplicate location ID.");
    expectLoadError("empty", "id,latitude,longitude\n\n", "The location file has no records.");
    std::string big = "id,latitude,longitude\n";
    for (std::size_t i = 0; i <= kMaxLocations; ++i) big += std::to_string(i) + ",0,0\n";
    expectLoadError("big", big, "Location limit is 2000.");
    try {
        loadLocations((std::filesystem::temp_directory_path() / "route_unit_missing.csv").string().c_str());
        check(false, "missing file: expected an error");
    } catch (const std::runtime_error& e) {
        check(std::string(e.what()) == "Cannot open location file.", "missing file message");
    }
}

void testDistances() {
    const Location a{1, 0, 0}, b{2, 0, 1}, east{3, 0, 179}, west{4, 0, -179};
    check(near(haversineKm(a, b), kDegreeKm), "one degree on the equator");
    check(near(haversineKm(a, a), 0.0), "zero distance to itself");
    check(near(haversineKm(a, b), haversineKm(b, a)), "distance is symmetric");
    check(near(haversineKm(east, west), 2 * kDegreeKm), "antimeridian uses the short arc");
    check(near(haversineKm({5, 90, 0}, {6, -90, 0}), 180 * kDegreeKm, 1e-6), "pole to pole is half a circle");
    const auto loc = equator({{1, 0}, {2, 3}, {3, 1}});
    const auto m = buildDistanceMatrix(loc);
    bool symmetric = m.size() == 9;
    for (std::size_t i = 0; i < 3; ++i)
        for (std::size_t j = 0; j < 3; ++j) symmetric = symmetric && m[i * 3 + j] == m[j * 3 + i];
    check(symmetric && m[0] == 0 && m[4] == 0 && m[8] == 0, "matrix is symmetric with a zero diagonal");
    check(near(m[0 * 3 + 1], 3 * kDegreeKm), "matrix entry matches haversineKm");
}

void testRouteChecks() {
    const std::vector<double> m = {0, 1, 2, 1, 0, 3, 2, 3, 0};
    check(validateRoute({0, 1, 2, 0}, 3, 0), "valid closed tour");
    check(!validateRoute({0, 1, 0}, 3, 0), "tour missing a stop");
    check(!validateRoute({0, 1, 1, 0}, 3, 0), "tour with a repeated stop");
    check(!validateRoute({1, 0, 2, 1}, 3, 0), "tour not starting at the depot");
    check(!validateRoute({0, 1, 2, 1}, 3, 0), "tour not ending at the depot");
    check(!validateRoute({0, 1, 5, 0}, 3, 0), "tour with an out-of-range index");
    check(near(routeDistance({0, 1, 2, 0}, m, 3), 1 + 3 + 2), "route distance includes the return leg");
    check(near(routeDistance({0, 0}, m, 3), 0), "depot-only route has zero length");
}

void testNearestNeighbor() {
    const auto single = equator({{100, 0}});
    const auto ms = buildDistanceMatrix(single);
    check(nearestNeighbor(single, ms, 0) == Route{0, 0}, "depot only gives depot -> depot");

    // IDs 20 and 10 are both one degree from the depot; the smaller ID must win
    // even though ID 20 comes first in the input.
    const auto tie = equator({{20, 1}, {100, 0}, {40, 3}, {10, -1}});
    const auto mt = buildDistanceMatrix(tie);
    const auto t = nearestNeighbor(tie, mt, 1);
    check(t == Route{1, 3, 0, 2, 1}, "equal distances go to the smaller ID");

    const auto line = equator({{30, 6}, {100, 0}, {20, 3}, {11, 1}});
    const auto ml = buildDistanceMatrix(line);
    const auto r = nearestNeighbor(line, ml, 1);
    check(r == Route{1, 3, 2, 0, 1} && validateRoute(r, 4, 1), "greedy order on a line");
    check(near(routeDistance(r, ml, 4), 12 * kDegreeKm, 1e-6), "line tour length is 12 degrees");
}

void testTwoOpt() {
    const double s = std::sqrt(2.0);
    const std::vector<double> sq = {0, 1, s, 1, 1, 0, 1, s, s, 1, 0, 1, 1, s, 1, 0};
    Route perimeter = {0, 1, 2, 3, 0};
    const auto st = twoOpt(perimeter, sq);
    check(perimeter == Route{0, 1, 2, 3, 0} && st.scans == 1 && st.moves == 0,
          "an optimal tour is unchanged after one scan");

    Route three = {0, 1, 2, 0};
    const std::vector<double> m3 = {0, 1, 1, 1, 0, 1, 1, 1, 0};
    check(twoOpt(three, m3).scans == 0, "fewer than 4 sites: no scans");

    Route empty;
    check(twoOpt(empty, m3).scans == 0, "empty tour is ignored safely");

    // Seeded random instance: depot stays fixed, tour stays valid, never gets
    // longer, and ends at a 2-opt local optimum.
    std::mt19937 rng(7205);
    std::uniform_real_distribution<double> lat(42.25, 42.38), lon(-71.17, -71.02);
    std::vector<Location> pts;
    for (int i = 0; i < 60; ++i) pts.push_back({i, lat(rng), lon(rng)});
    const auto m = buildDistanceMatrix(pts);
    const std::size_t depot = 17;
    auto tour = nearestNeighbor(pts, m, depot);
    const double before = routeDistance(tour, m, pts.size());
    const auto stats = twoOpt(tour, m);
    const double after = routeDistance(tour, m, pts.size());
    check(validateRoute(tour, pts.size(), depot), "refined tour is valid with the depot fixed");
    check(after <= before + 1e-12, "refinement never lengthens the tour");
    check(stats.scans < kMaxTwoOptScans && isTwoOptOptimal(tour, m), "converged tour is 2-opt optimal");
    check(stats.moves == stats.scans - 1, "every scan but the last applies one move");
}

void testComparison() {
    Result a{"NN", {}, 10.0, 0, {}}, b{"NN+2-opt", {}, 7.5, 0, {}}, zero{"NN", {}, 0.0, 0, {}};
    check(reduction({a, b}) == "25.000000", "percent saved relative to NN");
    check(reduction({zero, b}) == "N/A", "zero baseline gives N/A");
    check(reduction({a}) == "N/A", "one result gives N/A");

    const auto loc = equator({{1, 0}, {2, 1}, {3, 2}, {4, 3}});
    const auto m = buildDistanceMatrix(loc);
    const auto nn = runMethod(false, loc, m, 0);
    const auto opt = runMethod(true, loc, m, 0);
    check(nn.method == "NN" && opt.method == "NN+2-opt" && opt.km <= nn.km, "runMethod labels and orders results");
    check(formatRoute(nn, loc).rfind("1 -> ", 0) == 0, "formatRoute prints IDs from the depot");
}

}  // namespace

int main() {
    const std::vector<std::pair<const char*, std::function<void()>>> suites = {
        {"parsing", testParsing}, {"loader", testLoader}, {"distances", testDistances},
        {"route checks", testRouteChecks}, {"nearest neighbor", testNearestNeighbor},
        {"2-opt", testTwoOpt}, {"comparison", testComparison}};
    for (const auto& [name, run] : suites) {
        const int before = failures;
        run();
        std::cout << (failures == before ? "PASS " : "FAIL ") << name << '\n';
    }
    std::cout << (checks - failures) << '/' << checks << " unit checks passed\n";
    return failures == 0 ? 0 : 1;
}
