// Location records and CSV loading.
#pragma once

#include <string_view>
#include <vector>

namespace route {

// One delivery site: a unique non-negative ID and WGS84 coordinates in degrees.
struct Location {
    int id;
    double latitude;
    double longitude;
};

// Returns `text` without leading or trailing spaces, tabs, CR or LF.
std::string_view trim(std::string_view text);

// Parses a whole field as a non-negative int. Returns false for empty text,
// trailing characters, negative values or values outside the int range.
bool parseId(std::string_view text, int& id);

// Reads a CSV with the header "id,latitude,longitude" and 1 to kMaxLocations rows.
// Blank lines are skipped; a UTF-8 byte-order mark before the header is accepted.
// Throws std::runtime_error naming the line for: a missing file, a wrong header,
// a row without exactly three fields, an invalid ID, a latitude outside [-90, 90],
// a longitude outside [-180, 180], a duplicate ID, too many rows, or no rows.
// Time O(n log n) for n rows (duplicate check uses a balanced-tree set).
std::vector<Location> loadLocations(const char* filename);

}  // namespace route
