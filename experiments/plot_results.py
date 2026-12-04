"""Draw the report figures from the program and the archived measurements.

Run from the repository root after building:
    python experiments/plot_results.py build/route_optimizer --output-dir build/figures

Writes three PNG files:
  routes_20.png  NN and NN+2-opt tours on the 20-branch input (routes come from the program)
  runtime.png    mean time per tour vs. number of sites (from experiments/batch.csv)
  length.png     tour length vs. number of sites, with the exact optimum where known
Requires matplotlib (see requirements.txt).
"""
import argparse
import csv
import math
import subprocess
import tempfile
from collections import defaultdict
from pathlib import Path
from statistics import mean

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parents[1]
SIZES = (5, 10, 20, 26)
NAVY, RED, GREY = "#002366", "#C8102E", "#555555"


def read_points(path):
    with path.open(newline="", encoding="utf-8-sig") as f:
        return {int(r["id"]): (float(r["latitude"]), float(r["longitude"])) for r in csv.DictReader(f)}


def run_compare(binary, dataset):
    """Return the two result rows (NN, NN+2-opt) exported by the program."""
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp) / "routes.csv"
        subprocess.run([str(binary), dataset, "1", "compare", str(out)], cwd=ROOT,
                       check=True, stdout=subprocess.DEVNULL)
        with out.open(newline="", encoding="utf-8") as f:
            return list(csv.DictReader(f))


def plot_routes(binary, out_dir):
    dataset = "data/boston-20.csv"
    points = read_points(ROOT / dataset)
    rows = run_compare(binary, dataset)
    k = math.cos(math.radians(42.32))  # equal-area look at Boston's latitude
    fig, axes = plt.subplots(1, 2, figsize=(7.0, 3.6), dpi=200)
    for ax, row, colour in zip(axes, rows, (NAVY, RED)):
        ids = [int(x) for x in row["route"].split(" -> ")]
        xs = [points[i][1] * k for i in ids]
        ys = [points[i][0] for i in ids]
        ax.plot(xs, ys, color=colour, lw=1.6)
        ax.scatter(xs[1:-1], ys[1:-1], s=14, color="#1A1A1A", zorder=3)
        ax.scatter([xs[0]], [ys[0]], s=50, marker="s", color=colour, edgecolors="white", zorder=4)
        ax.annotate("West End (depot)", (xs[0], ys[0]), xytext=(6, -2), textcoords="offset points",
                    fontsize=7, va="top")
        ax.set_title(f"{row['method']}: {float(row['km']):.1f} km", color=colour, fontsize=10, fontweight="bold")
        ax.set_aspect("equal")
        ax.set_xticks([]); ax.set_yticks([])
    fig.text(0.5, 0.02, "20 Boston library branches; straight-line legs. x = longitude * cos(42.3 deg), y = latitude.",
             ha="center", fontsize=7, color=GREY)
    fig.tight_layout(rect=(0, 0.05, 1, 1))
    fig.savefig(out_dir / "routes_20.png")
    plt.close(fig)


def plot_runtime(batch_csv, out_dir):
    groups = defaultdict(list)
    with batch_csv.open(newline="", encoding="utf-8-sig") as f:
        for row in csv.DictReader(f):
            groups[int(row["sites"]), row["method"]].append(float(row["mean_us"]))
    fig, ax = plt.subplots(figsize=(5.0, 3.2), dpi=200)
    for method, colour in (("NN", NAVY), ("NN+2-opt", RED)):
        ys = [mean(groups[n, method]) for n in SIZES]
        ax.plot(SIZES, ys, marker="o", color=colour, label=method, lw=2)
        dy, va = (-11, "top") if method == "NN" else (6, "bottom")  # NN below, 2-opt above
        for n, y in zip(SIZES, ys):
            ax.annotate(f"{y:.3f}", (n, y), xytext=(0, dy), textcoords="offset points",
                        ha="center", va=va, fontsize=7, color=colour)
    ax.set_xlabel("Sites n (including the depot)")
    ax.set_ylabel("Mean time per tour (microseconds)")
    ax.set_xticks(SIZES)
    ax.set_ylim(-0.25, 3.0)
    ax.grid(axis="y", color="#E0E0E0")
    ax.legend(frameon=False, loc="upper left")
    fig.tight_layout()
    fig.savefig(out_dir / "runtime.png")
    plt.close(fig)


def plot_length(binary, exact_csv, out_dir):
    nn, opt = [], []
    for n in SIZES:
        a, b = run_compare(binary, f"data/boston-{n}.csv")
        nn.append(float(a["km"])); opt.append(float(b["km"]))
    exact = {}
    if exact_csv.exists():
        with exact_csv.open(newline="", encoding="utf-8-sig") as f:
            exact = {int(r["sites"]): float(r["optimal_km"]) for r in csv.DictReader(f)}
    fig, ax = plt.subplots(figsize=(5.0, 3.2), dpi=200)
    width = 0.38
    xs = range(len(SIZES))
    ax.bar([x - width / 2 for x in xs], nn, width, color=NAVY, label="NN")
    ax.bar([x + width / 2 for x in xs], opt, width, color=RED, label="NN+2-opt")
    known = [(x, exact[n]) for x, n in zip(xs, SIZES) if n in exact]
    if known:
        ax.scatter([x + width / 2 for x, _ in known], [v for _, v in known], marker="_", s=400,
                   color="#1A1A1A", zorder=3, label="Exact optimum (Held-Karp)")
    ax.set_xticks(list(xs), [str(n) for n in SIZES])
    ax.set_xlabel("Sites n (including the depot)")
    ax.set_ylabel("Tour length (km)")
    ax.grid(axis="y", color="#E0E0E0")
    ax.legend(frameon=False, fontsize=8)
    fig.tight_layout()
    fig.savefig(out_dir / "length.png")
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("binary", type=Path, help="Path to the compiled route_optimizer")
    parser.add_argument("--output-dir", type=Path, default=ROOT / "build" / "figures")
    parser.add_argument("--batch", type=Path, default=ROOT / "experiments" / "batch.csv")
    parser.add_argument("--exact", type=Path, default=ROOT / "experiments" / "exact.csv")
    args = parser.parse_args()
    binary = args.binary.resolve()
    args.output_dir.mkdir(parents=True, exist_ok=True)
    plot_routes(binary, args.output_dir)
    plot_runtime(args.batch, args.output_dir)
    plot_length(binary, args.exact, args.output_dir)
    print(f"Wrote routes_20.png, runtime.png and length.png to {args.output_dir}")


if __name__ == "__main__":
    main()
