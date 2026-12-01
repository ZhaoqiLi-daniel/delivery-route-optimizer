#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace {
constexpr std::size_t kMaxLocations = 2000;
constexpr double kEarthRadiusKm = 6371.0;
constexpr double kDegreesToRadians = 3.14159265358979323846 / 180.0;

struct Location {
    int id;
    double latitude;
    double longitude;
};

std::string_view trim(std::string_view text) {
    constexpr std::string_view whitespace = " \t\r\n";
    const auto first = text.find_first_not_of(whitespace);
    if (first == std::string_view::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(whitespace) - first + 1);
}

bool parseId(std::string_view text, int& id) {
    text = trim(text);
    if (text.empty()) {
        return false;
    }
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, id);
    return result.ec == std::errc{} && result.ptr == end && id >= 0;
}

bool parseCoordinate(std::string_view text, double limit, double& coordinate) {
    std::istringstream field{std::string(trim(text))};
    field.imbue(std::locale::classic());
    return (field >> coordinate) && field.eof() &&
           std::isfinite(coordinate) && std::abs(coordinate) <= limit;
}

std::vector<Location> loadLocations(const char* filename) {
    std::ifstream input(filename);
    if (!input) {
        throw std::runtime_error("Cannot open location file.");
    }

    std::string line;
    std::getline(input, line);
    // Spreadsheet exports sometimes prepend a UTF-8 byte-order mark.
    if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        line.erase(0, 3);
    }
    if (trim(line) != "id,latitude,longitude") {
        throw std::runtime_error("Expected CSV header id,latitude,longitude.");
    }

    std::vector<Location> locations;
    std::set<int> ids;
    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        const std::string_view row = trim(line);
        if (row.empty()) {
            continue;
        }
        if (locations.size() == kMaxLocations) {
            throw std::runtime_error("Location limit is 2000.");
        }
        const std::string prefix = "Line " + std::to_string(lineNumber) + ": ";
        const auto first = row.find(',');
        if (first == std::string_view::npos) {
            throw std::runtime_error(prefix + "expected three fields.");
        }
        const auto second = row.find(',', first + 1);
        if (second == std::string_view::npos ||
            row.find(',', second + 1) != std::string_view::npos) {
            throw std::runtime_error(prefix + "expected three fields.");
        }
        Location location{};
        if (!parseId(row.substr(0, first), location.id)) {
            throw std::runtime_error(prefix + "location ID must be a non-negative integer.");
        }
        if (!parseCoordinate(row.substr(first + 1, second - first - 1),
                             90.0, location.latitude) ||
            !parseCoordinate(row.substr(second + 1), 180.0, location.longitude)) {
            throw std::runtime_error(prefix + "invalid latitude or longitude.");
        }
        if (!ids.insert(location.id).second) {
            throw std::runtime_error(prefix + "duplicate location ID.");
        }
        locations.push_back(location);
    }
    if (!input.eof() || input.bad()) {
        throw std::runtime_error("Could not finish reading the location file.");
    }
    if (locations.empty()) {
        throw std::runtime_error("The location file has no records.");
    }
    return locations;
}

double haversineKm(const Location& from, const Location& to) {
    const double fromLat = from.latitude * kDegreesToRadians;
    const double toLat = to.latitude * kDegreesToRadians;
    const double halfLat = (toLat - fromLat) / 2.0;
    const double halfLon = (to.longitude - from.longitude) * kDegreesToRadians / 2.0;
    const double sinLat = std::sin(halfLat);
    const double sinLon = std::sin(halfLon);
    const double a = sinLat * sinLat +
                     std::cos(fromLat) * std::cos(toLat) * sinLon * sinLon;
    return 2.0 * kEarthRadiusKm * std::asin(std::sqrt(std::clamp(a, 0.0, 1.0)));
}

std::vector<double> buildDistanceMatrix(const std::vector<Location>& locations) {
    const std::size_t n = locations.size();
    std::vector<double> matrix(n * n, 0.0);
    for (std::size_t from = 0; from < n; ++from) {
        for (std::size_t to = from + 1; to < n; ++to) {
            const double km = haversineKm(locations[from], locations[to]);
            matrix[from * n + to] = km;
            matrix[to * n + from] = km;
        }
    }
    return matrix;
}

std::vector<std::size_t> nearestNeighbor(const std::vector<Location>& locations,
                                         const std::vector<double>& matrix,
                                         std::size_t depot) {
    const std::size_t n = locations.size();
    std::vector<bool> visited(n, false);
    std::vector<std::size_t> route;
    route.reserve(n + 1);
    route.push_back(depot);
    visited[depot] = true;
    std::size_t current = depot;

    while (route.size() < n) {
        std::size_t best = n;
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
        route.push_back(best);
        visited[best] = true;
        current = best;
    }
    route.push_back(depot);
    return route;
}

bool validateRoute(const std::vector<std::size_t>& route, std::size_t n, std::size_t depot) {
    if (route.size() != n + 1 || route.front() != depot || route.back() != depot) {
        return false;
    }
    std::vector<bool> seen(n, false);
    for (std::size_t i = 0; i < n; ++i) {
        const auto stop = route[i];
        if (stop >= n || seen[stop]) {
            return false;
        }
        seen[stop] = true;
    }
    return true;
}

double routeDistance(const std::vector<std::size_t>& route,
                     const std::vector<double>& matrix, std::size_t n) {
    double total = 0.0;
    for (std::size_t i = 1; i < route.size(); ++i) {
        total += matrix[route[i - 1] * n + route[i]];
    }
    return total;
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "Usage: route_optimizer <locations.csv> <depot-id>\n";
        return 1;
    }

    try {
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
        const auto matrix = buildDistanceMatrix(locations);
        const auto route = nearestNeighbor(locations, matrix, depot);
        if (!validateRoute(route, locations.size(), depot)) {
            throw std::runtime_error("Generated route failed validation.");
        }

        std::cout << "Nearest Neighbor route\n"
                  << "Depot: " << depotId << "\n"
                  << "Delivery stops: " << locations.size() - 1 << "\n"
                  << "Route: ";
        for (std::size_t i = 0; i < route.size(); ++i) {
            if (i > 0) {
                std::cout << " -> ";
            }
            std::cout << locations[route[i]].id;
        }
        std::cout << "\nTotal distance: " << std::fixed << std::setprecision(4)
                  << routeDistance(route, matrix, locations.size()) << " km\n";
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
