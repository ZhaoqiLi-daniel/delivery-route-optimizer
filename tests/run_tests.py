"""Exercise the compiled command-line program with independent expectations."""

import argparse
import json
import math
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parent.parent


def expected_route(ids, degrees):
    distance = 6371.0 * math.pi * degrees / 180.0
    order = " -> ".join(map(str, ids))
    return (
        "Nearest Neighbor route\n"
        f"Depot: {ids[0]}\n"
        f"Delivery stops: {len(ids) - 2}\n"
        f"Route: {order}\n"
        f"Total distance: {distance:.4f} km\n"
    )


def check(binary, name, arguments, exit_code, expected_stdout="", expected_stderr=""):
    run = subprocess.run(
        [str(binary), *(str(argument) for argument in arguments)],
        cwd=ROOT, text=True, capture_output=True, timeout=30, encoding="utf-8",
    )
    passed = (run.returncode, run.stdout, run.stderr) == (
        exit_code, expected_stdout, expected_stderr,
    )
    print(f"{'PASS' if passed else 'FAIL'} {name}")
    if not passed:
        print(f"  Expected: {(exit_code, expected_stdout, expected_stderr)!r}")
        print(f"  Actual:   {(run.returncode, run.stdout, run.stderr)!r}")
    return {
        "name": name, "arguments": [str(arg) for arg in arguments],
        "expected": {"exit": exit_code, "stdout": expected_stdout, "stderr": expected_stderr},
        "actual": {"exit": run.returncode, "stdout": run.stdout, "stderr": run.stderr},
        "passed": passed,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--json", type=Path, help="Optional path for full run evidence")
    args = parser.parse_args()
    binary = args.binary.resolve()

    with tempfile.TemporaryDirectory() as temporary:
        over_limit = Path(temporary) / "over_limit.csv"
        over_limit.write_text(
            "id,latitude,longitude\n"
            + "".join(f"{i},0,0\n" for i in range(2001)),
            encoding="utf-8",
        )
        results = [
            check(binary, "Normal", ["samples/normal.csv", 100], 0,
                  expected_route([100, 11, 20, 30, 100], 12)),
            check(binary, "Equal-distance tie", ["samples/tie.csv", 100], 0,
                  expected_route([100, 10, 20, 40, 100], 8)),
            check(binary, "Depot only", ["samples/depot_only.csv", 100], 0,
                  expected_route([100, 100], 0)),
            check(binary, "Antimeridian", ["samples/antimeridian.csv", 100], 0,
                  expected_route([100, 200, 100], 4)),
            check(binary, "Invalid latitude", ["tests/fixtures/invalid_latitude.csv", 100], 1,
                  expected_stderr="Error: Line 3: invalid latitude or longitude.\n"),
            check(binary, "Duplicate ID", ["tests/fixtures/duplicate_id.csv", 100], 1,
                  expected_stderr="Error: Line 3: duplicate location ID.\n"),
            check(binary, "Empty dataset", ["tests/fixtures/empty.csv", 100], 1,
                  expected_stderr="Error: The location file has no records.\n"),
            check(binary, "Unknown depot", ["samples/normal.csv", 999], 1,
                  expected_stderr="Error: Depot ID 999 was not found.\n"),
            check(binary, "Malformed value", ["tests/fixtures/trailing_coordinate_text.csv", 100], 1,
                  expected_stderr="Error: Line 3: invalid latitude or longitude.\n"),
            check(binary, "Extra CSV field", ["tests/fixtures/extra_column.csv", 100], 1,
                  expected_stderr="Error: Line 2: expected three fields.\n"),
            check(binary, "Missing file", ["tests/fixtures/nonexistent.csv", 100], 1,
                  expected_stderr="Error: Cannot open location file.\n"),
            check(binary, "Larger dataset", ["samples/large_equator.csv", 0], 0,
                  expected_route([*range(501), 0], 100)),
            check(binary, "Oversized dataset", [over_limit, 0], 1,
                  expected_stderr="Error: Location limit is 2000.\n"),
        ]

    passed = sum(result["passed"] for result in results)
    print(f"{passed}/{len(results)} passed")
    if args.json:
        args.json.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    return 0 if passed == len(results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
