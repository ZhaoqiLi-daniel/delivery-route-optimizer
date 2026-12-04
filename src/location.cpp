#include "location.hpp"

#include "config.hpp"

#include <charconv>
#include <cmath>
#include <fstream>
#include <locale>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>

namespace route {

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

namespace {

// Parses a whole field as a finite number with |value| <= limit.
// The classic locale keeps "." as the decimal point on every machine.
bool parseCoordinate(std::string_view text, double limit, double& coordinate) {
    std::istringstream field{std::string(trim(text))};
    field.imbue(std::locale::classic());
    return (field >> coordinate) && field.eof() &&
           std::isfinite(coordinate) && std::abs(coordinate) <= limit;
}

constexpr std::string_view kHeader = "id,latitude,longitude";
constexpr std::string_view kUtf8Bom = "\xEF\xBB\xBF";
constexpr double kMaxLatitude = 90.0;
constexpr double kMaxLongitude = 180.0;

}  // namespace

std::vector<Location> loadLocations(const char* filename) {
    std::ifstream input(filename);
    if (!input) {
        throw std::runtime_error("Cannot open location file.");
    }

    std::string line;
    std::getline(input, line);
    // Spreadsheet exports sometimes prepend a UTF-8 byte-order mark.
    if (line.compare(0, kUtf8Bom.size(), kUtf8Bom) == 0) {
        line.erase(0, kUtf8Bom.size());
    }
    if (trim(line) != kHeader) {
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
        // Stop before reading row 2,001 so an oversized file never reaches the matrix.
        if (locations.size() == kMaxLocations) {
            throw std::runtime_error("Location limit is " + std::to_string(kMaxLocations) + ".");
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
                             kMaxLatitude, location.latitude) ||
            !parseCoordinate(row.substr(second + 1), kMaxLongitude, location.longitude)) {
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

}  // namespace route
