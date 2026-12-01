# Delivery Route Optimizer

EECE 7205 Iteration 3 C++17 prototype based on the Delivery Route Optimizer proposal by Xiaoxing Tong. The proposed team is Zhaoqi Li, Xiaoxing Tong, and Junha Park.

This local prototype is a separate workspace snapshot based on the proposal. The team GitHub repository is [ZhaoqiLi-daniel/delivery-route-optimizer](https://github.com/ZhaoqiLi-daniel/delivery-route-optimizer). The remote source and its contribution history were unavailable during preparation of this snapshot.

## Problem and current progress

A driver selects a depot, visits each other location once, and returns to the depot. This prototype validates inputs, builds a symmetric Haversine distance matrix and generates a Nearest Neighbor tour. It checks that the tour starts and ends at the depot and visits every location exactly once before the final return. It prints the depot, stop count, visit order, and total distance in kilometers.

## Build and run

From the repository root, use any one of the following C++17 build commands.

**Zig C++ driver, Windows PowerShell**

```powershell
zig c++ -std=c++17 -Wall -Wextra -Wpedantic src/main.cpp -o route_optimizer.exe
.\route_optimizer.exe samples/normal.csv 100
.\route_optimizer.exe samples/tie.csv 100
python tests/run_tests.py .\route_optimizer.exe
```

**MSVC, Developer Command Prompt**

```bat
cl /std:c++17 /EHsc /W4 src\main.cpp /Fe:route_optimizer.exe /Fo:route_optimizer.obj
route_optimizer.exe samples\normal.csv 100
python tests\run_tests.py route_optimizer.exe
```

**GCC or Clang, Linux or macOS**

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic src/main.cpp -o route_optimizer
./route_optimizer samples/normal.csv 100
python3 tests/run_tests.py ./route_optimizer
```

Replace `g++` with `clang++` when using Clang. The C++ program uses the standard library. Python 3 is only needed for the optional test runner.

## Input format

```csv
id,latitude,longitude
100,0,0
11,0,1
20,0,3
```

IDs are unique, non-negative integers within the C++ `int` range. Latitude and longitude are finite decimal degrees in [-90, 90] and [-180, 180]. Each record has exactly three unquoted fields. Surrounding spaces, blank records, and an optional UTF-8 byte-order mark are accepted. The depot argument must match an ID in the file. The prototype accepts 1 through 2,000 locations. It returns exit status 0 for a successful tour and 1 for invalid input.

## Algorithms and data

Nearest Neighbor always selects the closest unvisited location. On equal computed distances it selects the smaller numeric ID. The depot-only case has zero delivery stops and a total of 0 km. See [design notes](design/nearest_neighbor.md) and [tests](tests/run_tests.py).

All bundled coordinates are synthetic. The proposal identifies the [City of Boston Public Libraries GIS layer](https://gisportal.boston.gov/arcgis/rest/services/CityServices/OpenData/MapServer/6) as the intended real-data source for later experiments.

## Limits and next steps

The route uses great-circle distance, with road distances, traffic, scheduling, vehicle capacity, and time windows outside the model. Nearest Neighbor is a heuristic. It can produce a suboptimal tour. Storage grows quadratically with location count.

Planned work includes CSV export, a menu for selecting methods, preparing Boston library coordinates, adding best-improvement 2-opt, and measuring both methods on shared datasets. The planned 2-opt search will keep the depot fixed, stop after a scan without an improvement or 100 scans, and report improvement relative to Nearest Neighbor.