// Compile this file alone to benchmark the same internal functions as the CLI.
#define main routeApplicationMain
#include "../src/main.cpp"
#undef main

int main() {
    constexpr int calls = 20000;
    constexpr int repeats = 12;
    volatile std::size_t checksum = 0;
    std::cout << "sites,trial,method,calls,total_ms,mean_us,km\n";
    for (int n : {5,10,20,26}) {
        const auto input = "data/boston-" + std::to_string(n) + ".csv";
        const auto loc = loadLocations(input.c_str());
        const auto matrix = buildDistanceMatrix(loc);
        if (loc.front().id != 1) return 1;
        for (int trial = 0; trial <= repeats; ++trial) {
            for (int slot = 0; slot < 2; ++slot) {
                const bool improve = (trial + slot) % 2 != 0;
                const auto start = Clock::now();
                for (int i = 0; i < calls; ++i) {
                    auto route = nearestNeighbor(loc, matrix, 0);
                    if (improve) twoOpt(route, matrix);
                    checksum += route[1];
                }
                const auto us = std::chrono::duration<double,std::micro>(Clock::now()-start).count();
                const auto check = runMethod(improve, loc, matrix, 0);
                if (trial) std::cout << n << ',' << trial << ',' << check.method << ',' << calls
                                     << ',' << std::setprecision(12) << us/1000 << ',' << us/calls
                                     << ',' << check.km << '\n';
            }
        }
    }
    return checksum == 0;
}
