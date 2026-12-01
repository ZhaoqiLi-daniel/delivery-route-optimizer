# Delivery Route Optimizer

EECE 7205 C++17 application for a small delivery service or a team moving materials between branches. A dispatcher supplies a CSV and a depot ID. One vehicle visits each other location once and returns to the depot.

The program validates the input, builds a Haversine distance matrix, and compares a Nearest Neighbor (NN) route with the same route refined by best-improvement 2-opt. It prints the visit order, total distance in kilometers, and algorithm runtime. Comparison mode also reports the percentage distance saved and can export both routes and their metrics to CSV.

## Build and run

Run the commands from the repository root. The application uses the C++ standard library. Use Python 3 for tests and experiment scripts.

**Windows | Visual Studio x64 Developer Command Prompt**

```bat
mkdir build
cl /nologo /std:c++17 /EHsc /O2 /W4 src\main.cpp /Fo:build\route_optimizer.obj /Fe:build\route_optimizer.exe
build\route_optimizer.exe data\boston-5.csv 1 compare build\comparison.csv
build\route_optimizer.exe samples\depot_only.csv 100 compare
build\route_optimizer.exe data\boston-26.csv 1 menu
```

**Linux or macOS | GCC or Clang**

```sh
mkdir -p build
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic src/main.cpp -o build/route_optimizer
./build/route_optimizer data/boston-5.csv 1 compare build/comparison.csv
./build/route_optimizer samples/depot_only.csv 100 compare
./build/route_optimizer data/boston-26.csv 1 menu
```

The optional mode is `nn`, `opt`, `compare`, or `menu`. Omitting the mode runs the Iteration 3 baseline with its original console format. Menu options 1 and 2 run one method, 3 compares both, 4 saves the latest result, and 0 exits. Save to a new filename to keep earlier exports.

## Input and example results

Use the header `id,latitude,longitude` and 1 to 2,000 unquoted records. IDs are unique nonnegative integers within the C++ `int` range. Latitudes are in [-90, 90] and longitudes in [-180, 180], in WGS84 degrees. The depot ID must appear in the file.

| Input | Mode | Expected result |
| --- | --- | --- |
| `data/boston-5.csv`, depot 1 | `compare` | NN 29.290894 km, NN + 2-opt 27.070653 km, 7.579970% shorter |
| `samples/depot_only.csv`, depot 100 | `compare` | Both routes are `100 -> 100` and 0 km. Reduction is `N/A`. |

The model uses straight-line great-circle distances on a sphere with radius 6,371 km. It leaves road networks, traffic, time windows and vehicle capacity outside the scope. Both methods construct feasible tours. The 2-opt search accepts only improving moves and stops after a scan without improvement or after 100 scans. Neither method guarantees the shortest possible tour.

## Project files

| Path | Contents |
| --- | --- |
| [src/](src/) | C++ application and 2-opt implementation |
| [design/](design/) | Proposal scope, program flow and algorithm pseudocode |
| [data/](data/) | Boston GIS snapshot, branch names and four benchmark inputs |
| [samples/](samples/) | Synthetic demo and regression inputs |
| [tests/](tests/) | Test commands, fixtures and expected behavior |
| [experiments/](experiments/) | Archived measurements, evaluation protocol and reproduction commands |

The real-data inputs are simulated delivery stops from the City of Boston Public Libraries GIS layer 6. The source snapshot, exact query and subset generation method are documented with the experiments.

The final report names Zhaoqi Li and Xiaoxing Tong as the Iteration 4 team. The [design notes](design/overview.md) record the proposed responsibilities and GitHub workflow. 
