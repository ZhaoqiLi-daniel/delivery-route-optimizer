"""Calculate mean microseconds per tour from the paired benchmark CSV."""
import argparse
import csv
from collections import defaultdict
from pathlib import Path
from statistics import mean
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    args = parser.parse_args()

    groups = defaultdict(dict)
    with args.input.open(newline="", encoding="utf-8-sig") as raw:
        for row in csv.DictReader(raw):
            sites, trial = int(row["sites"]), int(row["trial"])
            method = row["method"]
            if sites not in (5, 10, 20, 26) or method not in ("NN", "NN+2-opt"):
                parser.error(f"Unexpected benchmark group {sites}, {method}")
            if int(row["calls"]) != 20000 or trial in groups[sites, method]:
                parser.error(f"Unexpected call count or duplicate trial in {sites}, {method}")
            groups[sites, method][trial] = float(row["mean_us"])

    methods = ("NN", "NN+2-opt")
    sizes = (5, 10, 20, 26)
    trials = set(range(1, 13))
    for sites in sizes:
        for method in methods:
            if groups[sites, method].keys() != trials:
                parser.error(f"Expected trials 1 to 12 for {sites}, {method}")

    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(("sites", "nn_mean_us", "opt_mean_us"))
    for sites in sizes:
        out.writerow([sites, *(f"{mean(groups[sites, method].values()):.6f}" for method in methods)])


if __name__ == "__main__":
    main()
