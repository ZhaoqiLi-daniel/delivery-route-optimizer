# Delivery Route Optimizer

EECE 7205 (Fall 2026) final project, Team 13. A C++17 command-line program for a small delivery service or a team that moves materials between branches. A dispatcher supplies a CSV of locations and a depot ID; one vehicle leaves the depot, visits every other location once and returns.

The program validates the input, builds a Haversine distance matrix and compares two methods on the same matrix: a greedy **Nearest Neighbor (NN)** tour and the same tour refined by **best-improvement 2-opt**. It prints the visit order, total kilometres and runtime, reports the percentage saved, and can export both routes to CSV. A menu mode lets a user run either method, compare them and save results.

**Team:** Zhaoqi Li and Xiaoxing Tong. Junha Park took part in the Iteration 2 planning and left the project before Iteration 4.

## Results at a glance

Real data: the first n Boston Public Library branches, depot West End (ID 1). Runtime is the mean time per tour over 240,000 tours (archived run: Intel Core i7-14650HX, Windows x64, MSVC 19.51, `/O2`). The exact optimum comes from the Held-Karp dynamic program in `experiments/exact_check.cpp`.

| Sites n | NN (km) | NN + 2-opt (km) | Saved | Exact optimum (km) | NN mean (µs) | NN + 2-opt mean (µs) |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 5 | 29.291 | 27.071 | 7.58% | 27.071 | 0.076 | 0.105 |
| 10 | 42.602 | 35.264 | 17.22% | 35.264 | 0.127 | 0.304 |
| 20 | 63.837 | 46.519 | 27.13% | 46.519 | 0.332 | 1.538 |
| 26 | 64.774 | 59.283 | 8.48% | not computed | 0.521 | 2.571 |

2-opt shortened every tour and matched the exact optimum at 5, 10 and 20 sites; NN was 8.2%, 20.8% and 37.2% above it. Held-Karp at 26 sites would need about 6.7 GB, so the exact gap there is unknown. Running both methods from each of the 26 branches as the depot found a 58.399 km tour, so the West End 2-opt tour is at least 1.51% above the optimum (`experiments/depots.csv`).

## Requirements

| Tool | Needed for | Notes |
| --- | --- | --- |
| C++17 compiler | the program, tests, experiments | GCC 9+, Clang 10+ or Visual Studio 2019+ (MSVC). Standard library only. |
| CMake 3.20+ *or* GNU Make | building | CMake is included with Visual Studio 2022. |
| Python 3.8+ | test runners and experiment scripts | Standard library only. |
| matplotlib | report figures only | `pip install -r requirements.txt` |

## Build

**Linux or macOS (Make)**

```sh
make            # builds build/route_optimizer and the test/experiment programs
make test       # runs every test
```

**Any platform, including Visual Studio (CMake)** — run in a terminal, or a *Developer Command Prompt for VS* on Windows:

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

With the Visual Studio generator the programs are written to `build\Release\`; with Make or Ninja they are in `build/`.

**Windows without CMake (Developer Command Prompt for VS)**

```bat
mkdir build
cl /nologo /std:c++17 /EHsc /O2 /W4 /Isrc src\*.cpp /Fo:build\ /Fe:build\route_optimizer.exe
```

The code compiles without warnings under `-Wall -Wextra -Wpedantic` (GCC) and `/W4` (MSVC).

## Run

```text
route_optimizer <locations.csv> <depot-id> [nn|opt|compare|menu] [results.csv]
```

| Mode | What it does |
| --- | --- |
| *(none)* | Nearest Neighbor only, in the original Iteration 3 output format |
| `nn` / `opt` | Nearest Neighbor, or NN followed by 2-opt |
| `compare` | Both methods on the same matrix, plus the percentage saved (`N/A` for a zero-length baseline) |
| `menu` | Interactive: `1` NN, `2` NN + 2-opt, `3` compare, `4` save the latest result to CSV, `0` exit |

A fifth argument saves the results of a batch mode to CSV. Invalid input prints `Error: ...` on standard error and exits with code 1; an invalid menu choice re-prompts.

```text
$ build/route_optimizer data/boston-5.csv 1 compare build/comparison.csv
NN | depot 1 | 4 stops | 29.290894 km | 0.913000 us
Route: 1 -> 5 -> 4 -> 2 -> 3 -> 1
NN+2-opt | depot 1 | 4 stops | 27.070653 km | 0.498000 us
Route: 1 -> 5 -> 2 -> 3 -> 4 -> 1
Reduction (%): 7.579970
```

Times printed by a single run vary from run to run; use the benchmark below for comparisons. The exported CSV has the columns `dataset, n, depot, method, km, runtime_us, matrix_us, matrix_bytes, scan_limit, scans, moves, reduction_pct, route`.

**Input format.** Header `id,latitude,longitude`, then 1 to 2,000 rows of three unquoted fields. IDs are unique non-negative integers; latitude is in [-90, 90] and longitude in [-180, 180], WGS84 degrees. The depot ID must appear in the file.

## Tests

`make test` or `ctest` runs four test programs from the repository root:

| Program | Covers |
| --- | --- |
| `tests/unit_tests.cpp` (48 checks) | ID parsing; loader (BOM, CRLF, blank lines, boundary coordinates, every error message, 2,001-row limit, missing file); Haversine (known arcs, symmetry, antimeridian, poles); matrix symmetry; route validation; NN tie rule and depot-only case; 2-opt on optimal, tiny, empty and seeded random tours (depot fixed, never longer, ends 2-opt optimal); percentage saved |
| `tests/square.cpp` | Known answer: a crossed unit square drops from 2 + 2√2 to 4 in one move |
| `tests/run_tests.py` (13 cases) | The command-line program end to end: exact output and exit code for normal, tie, depot-only, antimeridian, 501-site and invalid inputs |
| `tests/integration.py` (4 checks) | Menu session with invalid choices and saving, export-path errors, two-site round trip, 100-scan cap on 1,500 seeded random sites (seed 7205) |

## Reproduce the results

Run from the repository root after `make` (with CMake, replace `build/` by the folder that holds the programs).

| Result | Command | Archived output |
| --- | --- | --- |
| Exact optimum and gaps | `build/exact_check > build/exact.csv` | `experiments/exact.csv` |
| Runtime benchmark (raw batches) | `build/batch > build/batch.csv` | `experiments/batch.csv` |
| Runtime means in the table | `python experiments/summarize_batches.py build/batch.csv` | means of `experiments/batch.csv` |
| Data subsets, route checks, single-run timings | `python experiments/reproduce.py build/route_optimizer --output-dir build/reproduced` | `data/boston-*.csv`, `experiments/runs.csv`, `experiments/summary.csv` |
| Scaling (50 to 1,600 synthetic sites) and depot sensitivity | `python experiments/scaling.py build/route_optimizer --output-dir build` | `experiments/scaling.csv`, `experiments/depots.csv` |
| Report figures | `python experiments/plot_results.py build/route_optimizer --output-dir build/figures` | — |

`make results` and `make figures` run the same commands. Route lengths, the exact optimum and the data subsets are deterministic; timings change with the hardware and compiler. `experiments/README.md` describes the benchmark protocol.

## Data

| Item | Value |
| --- | --- |
| Source | City of Boston, *Public Libraries* GIS layer 6 (CityServices/OpenData), <https://gisportal.boston.gov/arcgis/rest/services/CityServices/OpenData/MapServer/6> |
| Snapshot | Downloaded November 30, 2026; the layer description gives January 2014 as its update date. Saved as `data/boston-source.json`. |
| License | City of Boston open data. The City's open-data portal publishes datasets under the Open Data Commons Public Domain Dedication and License (PDDL) by default. We credit the City as the source. |
| Size | 26 branch libraries; 325 branch pairs, 0.87 to 15.47 km apart (median 5.91 km) |
| Preparation | `objectid_1` becomes the ID, `y`/`x` latitude/longitude (WGS84). Sorted by ID; the first 5, 10, 20 and 26 rows form `data/boston-{5,10,20,26}.csv`. `data/branches.csv` maps IDs to branch names. No download is needed: `experiments/reproduce.py` rebuilds the subsets from the snapshot. |
| Synthetic inputs | `samples/` (equator, tie, antimeridian, 501 sites) and `tests/fixtures/` (invalid files) |

## Algorithms and complexity

n = number of sites including the depot, p = number of 2-opt scans (1 ≤ p ≤ 100).

| Step | Time | Extra space |
| --- | --- | --- |
| Load and validate CSV | O(n log n) (ID set) | Θ(n) |
| Distance matrix (Haversine, each pair once) | Θ(n²) | Θ(n²): 8n² bytes, 5,408 B at n = 26 |
| Nearest Neighbor (smaller ID wins exact ties) | Θ(n²) best and worst case | Θ(n) |
| One 2-opt scan: n(n−3)/2 pairs, O(1) gain each, O(n) reversal | Θ(n²) | O(1) |
| NN + 2-opt | Θ(n² + p·n²) | Θ(n) |
| Held-Karp exact check (validation only) | Θ(2ⁿ·n²) | Θ(2ⁿ·n) |

The best case for 2-opt is one scan (the NN tour is already 2-opt optimal); the worst case is the 100-scan cap. The parameters (2,000-site limit, Earth radius, 100-scan cap and the 1e-12 km minimum gain) are defined once in `src/config.hpp`. Pseudocode is in `design/`.

## Project structure

| Path | Contents |
| --- | --- |
| `src/config.hpp` | All parameters |
| `src/location.*` | `Location`, CSV parsing and validation |
| `src/distance.*` | Haversine distance and the flat distance matrix |
| `src/route.*` | Route validation and length |
| `src/nearest_neighbor.*` | Greedy tour construction |
| `src/two_opt.*` | Best-improvement 2-opt |
| `src/app.*` | Timing, comparison, CSV export and the menu |
| `src/main.cpp` | Command-line entry point |
| `tests/` | Unit tests, known-answer test, CLI and integration runners, invalid-input fixtures |
| `experiments/` | Benchmark, exact check, reproduction and figure scripts, archived results |
| `data/`, `samples/` | Real Boston inputs and synthetic inputs |
| `design/` | Program design and pseudocode |
| `Makefile`, `CMakeLists.txt`, `requirements.txt` | Build and environment files |

## Limitations

Straight-line distances on a sphere ignore roads, bridges and traffic; one vehicle, no time windows or capacity. All real-data results use one city and one depot, with nested subsets. 2-opt stops at a local optimum, and optimality was checked only up to 20 sites. The dense matrix limits inputs to 2,000 sites.

## AI use

OpenAI Codex assisted with the Iteration 4 code, tests and experiments. Claude Opus 5.5 (Anthropic) assisted with the final version: splitting the program into modules, the unit tests, the Held-Karp check, the scaling and depot script, the figure script, the build files, this documentation and the draft of the technical report. All results in this README were regenerated from this code.
