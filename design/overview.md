# Program design

The proposal selected a single-vehicle delivery tour so route length and running time could be compared on the same inputs. The program loads and validates a location CSV, accepts a depot ID, calculates distances, runs either or both methods, validates the tours, and can save the latest result to CSV.

## Data structures

| Structure | Purpose |
| --- | --- |
| `vector<Location>` | Keeps IDs and coordinates in indexed records |
| Flat symmetric `vector<double>` | Stores pairwise Haversine distances, with constant-time lookup at `i * n + j` |
| `vector<bool>` | Tracks visited locations during Nearest Neighbor and checks tour coverage |
| `vector<size_t>` | Holds tour indices in visit order and supports in-place segment reversal |
| `Result` | Keeps the method, route, distance, timing and 2-opt scan counts together |

## Major functions

| Function | Purpose |
| --- | --- |
| `loadLocations` | Reads and validates CSV records |
| `buildDistanceMatrix` | Stores the symmetric distances in kilometers |
| `dispatch` | Handles menu choices or a batch command |
| `nearestNeighbor` | Visits the closest unvisited stop and breaks exact ties by smaller ID |
| `twoOpt` | Applies the best improving edge exchange while keeping the depot fixed |
| `runMethod` | Times construction and returns the validated route and metrics |
| `validateRoute`, `routeDistance` | Check stop coverage and sum the route, including the return leg |
| `reduction`, `saveResults` | Calculate baseline-relative savings and write results to CSV |

## Main flow

```text
Read the CSV path, depot ID and optional mode
Validate the CSV and locate the depot
Build the symmetric distance matrix
IF no mode was supplied
    Build and validate the Nearest Neighbor tour and print the baseline output
ELSE
    Read a menu selection or use the supplied batch mode
    FOR each requested method
        Time Nearest Neighbor and apply 2-opt if requested
        Validate the route, calculate its distance and print the result
    IF both methods ran, display percentage reduction or N/A for a zero baseline
    IF requested, save the result rows to CSV
    IF in menu mode, repeat until Exit
```

See [the Iteration 3 baseline pseudocode](nearest_neighbor.md), [the Iteration 4 refinement pseudocode](two_opt.md), and [the test plan and expected results](../tests/README.md).

## Milestones, responsibilities and repository workflow

- Iteration 2 set the scope, data model and testing plan. The proposal records that Zhaoqi Li prepared the shared proposal draft and set up the repository. Xiaoxing Tong reviewed the requirements and explored the route-planning scope. Junha Park explored 2-opt and stopping conditions.
- The proposed programming assignments were data, input and menu integration for Li, Nearest Neighbor and route checks for Tong, and 2-opt and comparisons for Park. Each planned role included programming and testing. Park left the project before Iteration 4.
- Iteration 3 implemented and tested the CSV-to-route baseline on synthetic inputs. Iteration 4 added the menu, comparison, CSV export, Boston datasets, 2-opt and repeatable experiments.
- The agreed workflow was collaborator access to the shared repository, one feature branch per task, descriptive commits, and a pull request reviewed by another member before merging to `main`. The Iteration 4 report records the evaluated local snapshot and states that individual programming commits and peer reviews had yet to be recorded.

Team repository. [delivery-route-optimizer](https://github.com/ZhaoqiLi-daniel/delivery-route-optimizer)
