#!/usr/bin/env python3
"""usage: python3 scripts/compare.py solution_vOLD solution_vNEW
Reads out/results_<name>.csv for both and prints a comparison."""
import csv, sys

def load(name):
    with open(f"out/results_{name}.csv") as f:
        return {r["test"]: r for r in csv.DictReader(f)}

a, b = load(sys.argv[1]), load(sys.argv[2])
common = sorted(set(a) & set(b))

def stats(d):
    pts = [float(d[t]["points"]) for t in common]
    return (sum(pts) / max(1, len(pts)), sum(pts),
            max(int(d[t]["ms"]) for t in common),
            sum(1 for t in common if d[t]["valid"] == "0"))

for name, d in ((sys.argv[1], a), (sys.argv[2], b)):
    m, s, ms, inv = stats(d)
    print(f"{name}: mean={m:.4f} total={s:.4f} max_ms={ms} invalid={inv}")

diffs = [(float(b[t]["points"]) - float(a[t]["points"]), t) for t in common]
better = sum(1 for d, _ in diffs if d > 1e-9)
worse = sum(1 for d, _ in diffs if d < -1e-9)
print(f"improved={better} worse={worse} same={len(diffs)-better-worse}")
print("worst regressions:", [(t, round(d, 4)) for d, t in sorted(diffs)[:3]])
verdict = "KEEP" if stats(b)[3] == 0 and stats(b)[2] <= 4500 and stats(b)[1] >= stats(a)[1] else "REJECT / CHECK"
print("verdict:", verdict)
