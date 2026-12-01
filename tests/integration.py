"""Run the final interface and search-boundary checks from the project root."""
import csv
from pathlib import Path
import random
import subprocess
import sys
import tempfile

binary = Path(sys.argv[1]).resolve()
root = Path(__file__).resolve().parents[1]

def run(*args, stdin=""):
    return subprocess.run([binary, *args], cwd=root, input=stdin, text=True,
                          capture_output=True, timeout=30)

with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp) / "result.csv"
    sample = "samples/depot_only.csv"
    proc = run(sample, "100", "menu", out, stdin="4\nx\n1\n2\n3\n4\n0\n")
    assert proc.returncode == 0
    assert all(s in proc.stdout for s in ("Run a method first", "Invalid selection", "NN+2-opt", "Saved."))
    with out.open() as f:
        a,b = csv.DictReader(f)
    assert b["reduction_pct"] == "N/A" and b["route"] == "100 -> 100"
    print("PASS menu, invalid selection, save, zero baseline")
    assert run(sample, "100", "compare", "").stderr.strip() == "Error: Output CSV path is empty."
    assert run(sample, "100", "bad").returncode == 1
    assert run(sample, "100", "nn", sample).returncode == 1
    assert run(sample, "100", "opt", Path(tmp)/"missing"/"out.csv").returncode == 1
    print("PASS invalid mode and export path handling")
    assert run("samples/antimeridian.csv","100","opt",out).returncode == 0
    with out.open() as f:
        row = next(csv.DictReader(f))
    assert row["route"] == "100 -> 200 -> 100" and row["scans"] == "0"
    print("PASS two-location round trip")
    points = Path(tmp) / "stress.csv"
    rng = random.Random(7205)
    with points.open("w") as f:
        f.write("id,latitude,longitude\n")
        for i in range(1500):
            f.write(f"{i},{rng.uniform(-55,55)},{rng.uniform(-165,165)}\n")
    assert run(points,"0","compare",out).returncode == 0
    with out.open() as f:
        a,b = csv.DictReader(f)
    ids = list(map(int,b["route"].split(" -> ")))
    assert b["scans"] == b["moves"] == "100" and float(a["km"]) > float(b["km"])
    assert ids[0] == ids[-1] == 0 and sorted(ids[:-1]) == list(range(1500))
    print("PASS 100-scan cap on a 1,500-location synthetic route")
