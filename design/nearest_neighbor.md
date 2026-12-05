# Iteration 3 design notes

These notes expand the Nearest Neighbor pseudocode from the team's Iteration 2 proposal and served as the design for the Iteration 3 prototype.

## Nearest Neighbor

```text
NEAREST_NEIGHBOR(locations, distance, depot)
    visited = array of false values indexed by location
    visited[depot] = true
    route = [depot]
    current = depot
    REPEAT number_of_locations - 1 times
        best = none
        FOR each unvisited location i
            IF best is none OR distance[current, i] < distance[current, best]
               OR the distances are equal AND id[i] < id[best]
                best = i
        Append best to route
        visited[best] = true
        current = best
    Append depot to route
    RETURN route
```

Use a 1-D array of doubles for the symmetric distance matrix with index `from * n + to`. Compute each off-diagonal pair once using Haversine. Keep location records, route indices and visit flags in contiguous dynamic arrays. Include an explicit numeric ID tie-break because CSV row order is arbitrary.

Validate the input before building the matrix. Cap the input at 2,000 locations so that a very large CSV cannot force a huge n x n matrix allocation (see `kMaxLocations` in `src/config.hpp`). A complete graph with at least a depot always has a tour. For a depot alone, the route has two copies of the depot and zero legs to other stops.

Validate a route independently by checking length, both endpoints and uniqueness across the first `n` positions. Then sum consecutive matrix entries, including the return edge. With constant-time matrix lookup, Nearest Neighbor uses Θ(n²) time for n ≥ 2 and Θ(n) additional space, including the output route. Matrix construction and storage each use Θ(n²).

## Iteration 4

Run the same baseline and refine it with best-improvement 2-opt. Scan nonadjacent edge pairs, apply the best strict improvement by reversing the intervening segment, and keep the depot fixed. Stop when a scan finds no improvement or after 100 scans, following the proposal.
