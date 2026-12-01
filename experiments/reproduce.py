"""Rebuild the Boston subsets and verify both routes for every trial."""
import argparse
import csv
import json
import math
from pathlib import Path
from statistics import median
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
RUNS = 31


def write_table(path, rows):
    with path.open("w", newline="", encoding="utf-8") as out:
        writer = csv.DictWriter(out, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def distance(a, b):
    lat1, lon1, lat2, lon2 = map(math.radians, (*a, *b))
    h = math.sin((lat1-lat2)/2)**2 + math.cos(lat1)*math.cos(lat2)*math.sin((lon1-lon2)/2)**2
    return 12742 * math.atan2(math.sqrt(h), math.sqrt(max(0, 1-h)))


def verify(row, points):
    route = list(map(int, row["route"].split(" -> ")))
    assert route[0] == route[-1] == 1 and sorted(route[:-1]) == sorted(points)
    length = sum(distance(points[a], points[b]) for a,b in zip(route, route[1:]))
    assert math.isclose(length, float(row["km"]), rel_tol=1e-10)
    if row["method"] == "NN+2-opt" and int(row["scans"]) < 100:
        for i in range(1, len(route)-2):
            for j in range(i+1, len(route)-1):
                a,b,c,d = [points[route[k]] for k in (i-1,i,j,j+1)]
                assert distance(a,b)+distance(c,d) <= distance(a,c)+distance(b,d)+1e-10


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--output-dir", type=Path, default=ROOT,
                        help="Write regenerated data and timing files beneath this directory")
    args = parser.parse_args()
    binary = args.binary.resolve()
    output = args.output_dir.resolve()
    data = output / "data"
    results = output / "experiments"
    data.mkdir(parents=True, exist_ok=True)
    results.mkdir(parents=True, exist_ok=True)
    source = json.loads((ROOT / "data/boston-source.json").read_text(encoding="utf-8-sig"))
    assert source["spatialReference"]["wkid"] == 4326 and not source.get("exceededTransferLimit")
    records = sorted(source["features"], key=lambda f: f["attributes"]["objectid_1"])
    points = {f["attributes"]["objectid_1"]: (f["geometry"]["y"], f["geometry"]["x"]) for f in records}
    assert len(points) == len(records) == 26
    write_table(data / "branches.csv", [dict(id=f["attributes"]["objectid_1"], branch=f["attributes"]["branch"]) for f in records])
    raw, summary = [], []
    with tempfile.TemporaryDirectory() as tmp:
        exported = Path(tmp) / "routes.csv"
        for n in (5, 10, 20, 26):
            ids = list(points)[:n]
            dataset = f"data/boston-{n}.csv"
            write_table(output / dataset, [dict(id=i, latitude=points[i][0], longitude=points[i][1]) for i in ids])
            pairs = []
            for trial in range(RUNS + 1):
                subprocess.run([binary, dataset, "1", "compare", exported],
                               cwd=output, check=True, stdout=subprocess.DEVNULL)
                with exported.open(newline="", encoding="utf-8") as inp:
                    nn, opt = csv.DictReader(inp)
                for row in (nn, opt):
                    verify(row, {i:points[i] for i in ids})
                assert float(opt["km"]) <= float(nn["km"]) + 1e-10
                if trial:
                    raw.extend(dict(trial=trial, **row) for row in (nn, opt))
                    pairs.append((nn, opt))
            a, b = pairs[0]
            summary.append(dict(n=n, depot=1, trials=RUNS, nn_km=a["km"], opt_km=b["km"],
                                reduction_pct=b["reduction_pct"], nn_median_us=median(float(x["runtime_us"]) for x,y in pairs),
                                opt_median_us=median(float(y["runtime_us"]) for x,y in pairs),
                                matrix_median_us=median(float(x["matrix_us"]) for x,y in pairs),
                                matrix_bytes=a["matrix_bytes"], scans=b["scans"], moves=b["moves"]))
    write_table(results / "runs.csv", raw)
    write_table(results / "summary.csv", summary)
    print(f"Verified both routes on {len(summary)} subsets ({RUNS + 1} comparisons per subset).")


if __name__ == "__main__":
    main()
