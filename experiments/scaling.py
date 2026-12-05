"""Scaling and depot-sensitivity experiments for the technical report.

Run from the repository root after building:
    python experiments/scaling.py build/route_optimizer --output-dir build

Writes two CSV files (archived copies are in experiments/):
  scaling.csv  synthetic inputs of 50 to 1,600 sites, 5 seeded instances per size
  depots.csv   every one of the 26 Boston branches used as the depot

Both experiments call the compiled program in compare mode and read the result CSV
it exports, so they measure exactly the code in src/. Route lengths, scans and moves
are deterministic; timings are single runs and change with the hardware.
Standard library only.
"""
import argparse
import csv
import random
import subprocess
import tempfile
from pathlib import Path
from statistics import mean, median

ROOT = Path(__file__).resolve().parents[1]
SIZES = (50, 100, 200, 400, 800, 1600)
SEEDS = (7205, 7206, 7207, 7208, 7209)
# Bounding box of the 26 Boston branch libraries (data/boston-26.csv).
LAT = (42.2571, 42.3778)
LON = (-71.1679, -71.0286)
SCAN_LIMIT = 100


def run_compare(binary, dataset, depot, tmp):
    out = Path(tmp) / "result.csv"
    subprocess.run([str(binary), str(dataset), str(depot), "compare", str(out)],
                   cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
    with out.open(newline="", encoding="utf-8") as f:
        nn, opt = csv.DictReader(f)
    return nn, opt


def scaling(binary, tmp):
    rows = []
    for n in SIZES:
        runs = []
        for seed in SEEDS:
            rng = random.Random(seed * 10000 + n)
            path = Path(tmp) / f"uniform_{n}_{seed}.csv"
            with path.open("w", newline="") as f:
                f.write("id,latitude,longitude\n")
                for i in range(n):
                    f.write(f"{i},{rng.uniform(*LAT):.6f},{rng.uniform(*LON):.6f}\n")
            nn, opt = run_compare(binary, path, 0, tmp)
            scans = int(opt["scans"])
            pairs = n * (n - 3) // 2
            refine_us = float(opt["runtime_us"]) - float(nn["runtime_us"])
            runs.append({
                "nn_us": float(nn["runtime_us"]), "opt_us": float(opt["runtime_us"]),
                "matrix_us": float(nn["matrix_us"]), "nn_km": float(nn["km"]),
                "opt_km": float(opt["km"]), "saved": float(opt["reduction_pct"]),
                "scans": scans, "moves": int(opt["moves"]),
                "ns_per_pair": 1000.0 * refine_us / (scans * pairs),
            })
        rows.append({
            "n": n, "instances": len(runs),
            "nn_median_us": f"{median(r['nn_us'] for r in runs):.1f}",
            "opt_median_us": f"{median(r['opt_us'] for r in runs):.1f}",
            "matrix_median_us": f"{median(r['matrix_us'] for r in runs):.1f}",
            "nn_km_mean": f"{mean(r['nn_km'] for r in runs):.3f}",
            "opt_km_mean": f"{mean(r['opt_km'] for r in runs):.3f}",
            "saved_pct_mean": f"{mean(r['saved'] for r in runs):.2f}",
            "saved_pct_min": f"{min(r['saved'] for r in runs):.2f}",
            "saved_pct_max": f"{max(r['saved'] for r in runs):.2f}",
            "scans_mean": f"{mean(r['scans'] for r in runs):.1f}",
            "moves_mean": f"{mean(r['moves'] for r in runs):.1f}",
            "capped": sum(r["scans"] == SCAN_LIMIT for r in runs),
            "ns_per_pair_median": f"{median(r['ns_per_pair'] for r in runs):.3f}",
        })
        print(f"n={n}: saved {rows[-1]['saved_pct_mean']}%, scans {rows[-1]['scans_mean']}, "
              f"capped {rows[-1]['capped']}/{len(runs)}")
    return rows


def depots(binary, tmp):
    dataset = ROOT / "data" / "boston-26.csv"
    with dataset.open(newline="", encoding="utf-8-sig") as f:
        ids = sorted(int(r["id"]) for r in csv.DictReader(f))
    rows = []
    for depot in ids:
        nn, opt = run_compare(binary, dataset, depot, tmp)
        rows.append({"depot": depot, "nn_km": f"{float(nn['km']):.3f}",
                     "opt_km": f"{float(opt['km']):.3f}", "saved_pct": opt["reduction_pct"],
                     "scans": opt["scans"], "moves": opt["moves"]})
    return rows


def write(path, rows):
    with path.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("binary", type=Path)
    parser.add_argument("--output-dir", type=Path, default=ROOT / "build")
    args = parser.parse_args()
    binary = args.binary.resolve()
    args.output_dir.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        write(args.output_dir / "scaling.csv", scaling(binary, tmp))
        write(args.output_dir / "depots.csv", depots(binary, tmp))
    print(f"Wrote scaling.csv and depots.csv to {args.output_dir}")


if __name__ == "__main__":
    main()
