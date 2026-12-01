#include "../src/two_opt.hpp"
#include <cmath>
#include <iostream>

int main() {
    const double diagonal = std::sqrt(2.0);
    const std::vector<double> matrix = {0,1,diagonal,1, 1,0,1,diagonal,
                                        diagonal,1,0,1, 1,diagonal,1,0};
    std::vector<std::size_t> route = {0,2,1,3,0};
    const auto stats = twoOpt(route, matrix);
    if (route != std::vector<std::size_t>{0,1,2,3,0} || stats.moves != 1 || stats.scans != 2)
        return 1;
    std::cout << "PASS unit square: " << 2+2*diagonal << " -> 4; one move, two scans\n";
}
