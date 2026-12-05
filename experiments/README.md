# Algorithm comparison

The four inputs use 5, 10, 20 and 26 points from the City of Boston Public Libraries GIS layer 6. The archived response is in [boston-source.json](../data/boston-source.json). It was downloaded on November 30, 2026. The layer description gives January 2014 as its update date. Use `objectid_1` as the ID, `y` as latitude and `x` as longitude in WGS84 degrees. Sort by ID, take the first `n` rows and use West End (ID 1) as the depot. [City of Boston layer](https://gisportal.boston.gov/arcgis/rest/services/CityServices/OpenData/MapServer/6) · [Exact query](https://gisportal.boston.gov/arcgis/rest/services/CityServices/OpenData/MapServer/6/query?where=1%3D1&outFields=objectid_1%2Cbranch&outSR=4326&returnGeometry=true&f=json)

## Recorded results

The Iteration 4 report used an Intel Core i7-14650HX, Windows x64 and MSVC 19.51.36260 with `/std:c++17 /O2 /EHsc /W4`. Both methods used the same depot and distance matrix per dataset. The benchmark discarded a warm-up batch per method, then ran 12 paired batches with alternating method order and 20,000 tours per batch. The steady clock timed route construction, including the initial NN tour for the refinement. CSV input, matrix construction, post-batch validation and display were outside the timed interval. The mean covers 240,000 tours per method and size.

| Sites | NN mean (µs) | NN + 2-opt mean (µs) | NN (km) | NN + 2-opt (km) | Saved (%) | Moves |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 5 | 0.076 | 0.105 | 29.291 | 27.071 | 7.58 | 2 |
| 10 | 0.127 | 0.304 | 42.602 | 35.264 | 17.22 | 3 |
| 20 | 0.332 | 1.538 | 63.837 | 46.519 | 27.13 | 5 |
| 26 | 0.521 | 2.571 | 64.774 | 59.283 | 8.48 | 5 |

NN ran faster across all four sizes. Refinement shortened all four tours. The largest percentage saving was 27.13% at 20 sites. Extra scans account for the higher runtime. The four overlapping subsets, one depot and warm-cache timings limit conclusions about other cities or interactive response time. The shared double matrix requires `8n²` bytes on the benchmark machine (5,408 bytes at 26 sites), a calculated storage figure.

- [batch.csv](batch.csv) contains the 96 archived batch records used for the report means.
- [runs.csv](runs.csv) and [summary.csv](summary.csv) contain separate single-tour measurements, including visit orders, distances, scan counts and medians.

## Exact optimum (validation)

`exact_check.cpp` solves the 5-, 10- and 20-site inputs exactly with the Held-Karp dynamic program (Θ(2ⁿ·n²) time, Θ(2ⁿ·n) space) and reports how far each heuristic is from the optimum. The archived output is [exact.csv](exact.csv):

| Sites | Optimum (km) | NN gap | NN + 2-opt gap |
| ---: | ---: | ---: | ---: |
| 5 | 27.071 | 8.20% | 0.00% |
| 10 | 35.264 | 20.81% | 0.00% |
| 20 | 46.519 | 37.23% | 0.00% |

Five- and ten-site optima were also confirmed by enumerating every tour. At 26 sites the table would need about 6.7 GB, so that input is not checked exactly; the depot study below gives a bound instead.

## Scaling and depot sensitivity

`scaling.py` runs the compiled program in `compare` mode and reads the CSV it exports, so it measures the code in `src/`. It writes two files (archived copies: [scaling.csv](scaling.csv), [depots.csv](depots.csv)).

**Scaling.** Sizes 50, 100, 200, 400, 800 and 1,600 sites, drawn uniformly from the bounding box of the 26 branches (latitude 42.2571 to 42.3778, longitude -71.1679 to -71.0286), five instances per size with seeds 7205 to 7209, depot ID 0. Timings are single runs; the table reports medians over the five instances. The archived run used a Linux virtual machine (one vCPU, Intel Xeon at 2.10 GHz) and GCC 13.3.0 with `-std=c++17 -O2`.

| Sites | NN (ms) | NN + 2-opt (ms) | Matrix (ms) | Mean scans | Capped | Mean saved (%) |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 50 | 0.011 | 0.030 | 0.045 | 11.2 | 0/5 | 17.26 |
| 100 | 0.036 | 0.194 | 0.149 | 22.0 | 0/5 | 15.82 |
| 200 | 0.126 | 1.012 | 0.599 | 33.2 | 0/5 | 14.80 |
| 400 | 0.489 | 8.635 | 2.557 | 70.6 | 0/5 | 14.32 |
| 800 | 2.443 | 97.792 | 10.199 | 100.0 | 5/5 | 16.18 |
| 1,600 | 13.757 | 473.425 | 54.725 | 100.0 | 5/5 | 13.70 |

NN and the matrix grow with a fitted log-log slope of 2.05. NN + 2-opt grows faster (slope 2.70 from 50 to 400 sites) because the number of scans rises with n; from 800 sites every instance stops at the 100-scan cap with improving moves left.

**Depot sensitivity.** Each of the 26 branches in `data/boston-26.csv` serves once as the depot. NN gives 61.668 to 71.380 km and NN + 2-opt 58.399 to 60.723 km (11 different local optima), a saving of 4.04% to 16.96%. Every depot gives a tour through the same 26 sites, so the best one, 58.399 km from Parker Hill (ID 23), bounds the optimum: the West End 2-opt tour (59.283 km) is at least 1.51% above it.

## Reproduce the comparison

Build first (`make`, or CMake as in the main README) and run from the repository root. The scripts use the archived GIS snapshot and run offline. Keep new outputs in `build/` so the archived measurements are not overwritten.

```sh
build/exact_check > build/exact.csv
build/batch > build/batch.csv
python3 experiments/summarize_batches.py build/batch.csv
python3 experiments/reproduce.py build/route_optimizer --output-dir build/reproduced
python3 experiments/scaling.py build/route_optimizer --output-dir build
python3 experiments/plot_results.py build/route_optimizer --output-dir build/figures
```

`make results` runs the first five commands and `make figures` the last. On Windows with the Visual Studio generator the programs are in `build\Release\` (for example `build\Release\batch.exe > build\batch.csv`).

Run the summarizer on `experiments/batch.csv` to recover the report means. The reproduction script writes the regenerated inputs and a separate set of single-tour verification results under the selected directory. `plot_results.py` draws the route map, runtime and tour-length figures from the program's own output and the archived CSVs (it needs matplotlib). Route lengths and the exact optimum do not depend on the machine; timings change with the hardware and compiler.
