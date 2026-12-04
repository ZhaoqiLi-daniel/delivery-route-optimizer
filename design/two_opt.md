# Best-improvement 2-opt

This pseudocode records the design specified in the proposal and detailed in the Iteration 4 report; the implementation is `twoOpt` in `src/two_opt.cpp`. Start from the Nearest Neighbor tour and keep the depot fixed at both ends. The scan limit (100) and minimum gain (1e-12 km) are `kMaxTwoOptScans` and `kMinGainKm` in `src/config.hpp`.

```text
route = NEAREST_NEIGHBOR(locations, D, depot)
REPEAT up to 100 scans while the number of sites is at least 4
    bestGain = 1e-12 km
    bestPair = none
    FOR each pair of nonadjacent edges (a, b), (c, d) in route order
        gain = D[a, b] + D[c, d] - D[a, c] - D[b, d]
        IF gain > bestGain
            bestGain = gain
            bestPair = positions of b and c
    IF bestPair is none, stop
    Reverse the route segment between those positions, inclusive
RETURN route
```

With `n` sites including the depot, a scan evaluates `n(n-3)/2` pairs. Symmetric costs keep internal edge lengths unchanged when a segment is reversed. Gain evaluation takes constant time per pair and reversal takes O(n) time. With `p` executed scans, the complete method takes Θ(n² + p·n²) time with `1 ≤ p ≤ 100`: the best case is a single scan that finds no improving pair, and the worst case is the scan cap. Refinement uses O(1) additional space beyond the route. Both methods share the Θ(n²) matrix. A scan with no improving pair gives a 2-opt local optimum within the tolerance. Reaching the cap can leave further improving moves.
