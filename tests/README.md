# Tests

Build first and run from the repository root.

```sh
make test                                              # GCC or Clang
ctest --test-dir build -C Release --output-on-failure  # after a CMake build
```

`make test` runs, in order: `build/unit_tests`, `build/square`, `python3 tests/run_tests.py build/route_optimizer` and `python3 tests/integration.py build/route_optimizer`. Each prints PASS or FAIL per case and exits with a non-zero code on any failure.

`tests/unit_tests.cpp` calls the modules directly (48 checks): ID parsing, the CSV loader and each of its error messages, Haversine distances, matrix symmetry, route validation, the NN tie rule, 2-opt on optimal, tiny, empty and seeded random tours, and the percentage saved. The cases below exercise the compiled program.

| Case | Coverage | Expected result |
| --- | --- | --- |
| Four equatorial sites | Legacy NN | Tour `100 -> 11 -> 20 -> 30 -> 100`, 1334.3391 km |
| Equal-distance sites | Legacy NN | ID 10 wins over ID 20, tour 889.5594 km |
| Depot only | Legacy NN and compare | `100 -> 100`, zero km, reduction `N/A` in compare mode |
| Antimeridian | Legacy NN and refined mode | `100 -> 200 -> 100`, 444.7797 km, zero 2-opt scans |
| Invalid coordinate, trailing text, extra field, duplicate ID | Loader | An error identifies the invalid row and exits with code 1 |
| Header only, missing file, unknown depot | Loader and CLI | An error identifies the problem and exits with code 1 |
| 501 sites on the equator | Legacy NN | Visits IDs 0 through 500 in order and returns to 0 for 11119.4927 km |
| 2,001 sites | Loader | Rejects the input before allocating the distance matrix |
| Crossed unit square | 2-opt | Tour drops from about 4.82843 to 4 with one improving move and two scans |
| 1,500 seeded sites | Both methods | Complete tours, shorter refined tour, 100-scan cap reached |
| Menu and result export | Application | Invalid menu choice re-prompts and compare mode exports two rows |
| Invalid mode, blank filename, missing directory or input-file overwrite | Application | The command reports a failure and exits with code 1 |
| Boston subsets | Both methods | Each route starts and ends at depot 1, covers all stops and matches an independent distance calculation |

The synthetic equatorial distances follow from the shorter longitude arcs. The square uses unit edges and diagonals of length √2. The [Boston verification script](../experiments/reproduce.py) checks coverage, independently calculates Haversine lengths and checks for an improving edge exchange on converged tours. The [archived test log](../experiments/tests.txt) records the original application checks.
