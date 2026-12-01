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

## Reproduce the comparison

Run from the repository root after building the application. The scripts use the archived GIS snapshot and run offline. Keep the new outputs in `build/` to preserve the recorded measurements.

**Windows | Visual Studio x64 Developer Command Prompt**

```bat
cl /nologo /std:c++17 /EHsc /O2 /W4 experiments\batch.cpp /Fo:build\batch.obj /Fe:build\batch.exe
build\batch.exe > build\batch.csv
python experiments\summarize_batches.py build\batch.csv
python experiments\reproduce.py build\route_optimizer.exe --output-dir build\reproduced
```

**Linux or macOS | GCC or Clang**

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic experiments/batch.cpp -o build/batch
./build/batch > build/batch.csv
python3 experiments/summarize_batches.py build/batch.csv
python3 experiments/reproduce.py ./build/route_optimizer --output-dir build/reproduced
```

Run the summarizer on `experiments/batch.csv` to recover the report means. The reproduction script writes the regenerated inputs and a separate set of single-tour verification results under the selected directory. Changing the hardware or compiler will change the timing measurements.
