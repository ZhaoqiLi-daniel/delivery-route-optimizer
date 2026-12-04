// Known-answer test for 2-opt: a crossed tour of the unit square.
// Tour 0 -> 2 -> 1 -> 3 -> 0 uses two diagonals (length 2 + 2*sqrt(2) = 4.83);
// one exchange gives the perimeter 0 -> 1 -> 2 -> 3 -> 0 of length 4, and the
// second scan finds no further improvement.
#include "two_opt.hpp"

#include <cmath>
#include <iostream>

int main() {
    const double diagonal = std::sqrt(2.0);
    const std::vector<double> matrix = {0, 1, diagonal, 1, 1, 0, 1, diagonal,
                                        diagonal, 1, 0, 1, 1, diagonal, 1, 0};
    route::Route tour = {0, 2, 1, 3, 0};
    const auto stats = route::twoOpt(tour, matrix);
    if (tour != route::Route{0, 1, 2, 3, 0} || stats.moves != 1 || stats.scans != 2) {
        std::cout << "FAIL unit square\n";
        return 1;
    }
    std::cout << "PASS unit square: " << 2 + 2 * diagonal << " -> 4; one move, two scans\n";
    return 0;
}
