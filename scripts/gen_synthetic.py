#!/usr/bin/env python3
"""Generate synthetic instances (statement format) into tests/synthetic/.
Hidden feasible order guarantees precedence/interval/budget feasibility.
Families: mixed, gain (S structured on hidden successors), risk (R structured),
cost (wide pin/O spread, tight budget), plus one N=500 stress case."""
import os, random

def make(path, n, family, seed, budget_factor):
    rng = random.Random(seed)
    hidden = list(range(n)); rng.shuffle(hidden)
    hpos = [0]*n
    for k, x in enumerate(hidden): hpos[x] = k
    succ_hidden = {hidden[k]: hidden[k+1] for k in range(n-1)}
    Q = [round(rng.uniform(0, 100), 3) for _ in range(n)]
    if family == "cost":
        O = [rng.randint(0, 50000) for _ in range(n)]
        pin = [max(1, int(rng.lognormvariate(4.5, 1.5))) for _ in range(n)]
    else:
        O = [rng.randint(0, 2000) for _ in range(n)]
        pin = [rng.randint(1, 100) for _ in range(n)]
    pout = [rng.randint(1, 100) for _ in range(n)]
    S = [[0.0]*n for _ in range(n)]; R = [[0.0]*n for _ in range(n)]
    for i in range(n):
        for j in range(n):
            if i == j: continue
            if family == "gain":
                S[i][j] = rng.uniform(80, 100) if succ_hidden.get(i) == j else rng.uniform(0, 30)
                R[i][j] = rng.uniform(0, 0.2)
            elif family == "risk":
                S[i][j] = rng.uniform(0, 40)
                R[i][j] = rng.uniform(0, 0.05) if succ_hidden.get(i) == j else rng.uniform(0.5, 1.0)
            elif family == "cost":
                S[i][j] = rng.uniform(0, 10); R[i][j] = rng.uniform(0, 0.1)
            else:
                S[i][j] = rng.uniform(0, 100); R[i][j] = rng.uniform(0, 1)
    # DAG edges forward in hidden order
    edges = set(); target = min(n*3, n*(n-1)//2)
    tries = 0
    while len(edges) < target and tries < 20*target + 100:
        tries += 1
        a, b = rng.randrange(n), rng.randrange(n)
        if a >= b: continue
        edges.add((hidden[a], hidden[b]))
    edges = sorted(edges)
    width = max(1, n//4)
    intervals = []
    for i in range(n):
        l = max(0, hpos[i]-rng.randint(0, width)); r = min(n-1, hpos[i]+rng.randint(0, width))
        intervals.append((l+1, r+1))
    L0 = rng.randint(1, 200000)
    def cost_of(order):
        pref, c = L0, 0
        for x in order:
            c += pin[x]*pref + pout[x]*O[x]; pref += O[x]
        return c
    B = max(1, int(cost_of(hidden) * budget_factor))
    fmt = lambda v: f"{v:.3f}".rstrip('0').rstrip('.') if '.' in f"{v:.3f}" else f"{v:.3f}"
    with open(path, "w") as f:
        f.write(f"{n} {L0} {B}\n")
        for i in range(n): f.write(f"{fmt(Q[i])} {O[i]} {pin[i]} {pout[i]}\n")
        for i in range(n): f.write(" ".join(fmt(v) for v in S[i]) + "\n")
        for i in range(n): f.write(" ".join(fmt(v) for v in R[i]) + "\n")
        f.write(f"{len(edges)}\n")
        for u, v in edges: f.write(f"{u+1} {v+1}\n")
        for l, r in intervals: f.write(f"{l} {r}\n")
    print(f"{path}: n={n} fam={family} M={len(edges)} B={B} (hiddenCost={cost_of(hidden)})")

os.makedirs("tests/synthetic", exist_ok=True)
make("tests/synthetic/syn1_mixed60.in",    60,  "mixed", 11, 2.0)
make("tests/synthetic/syn2_mixed200.in",   200, "mixed", 12, 2.0)
make("tests/synthetic/syn3_gain120.in",    120, "gain",  13, 2.5)
make("tests/synthetic/syn4_risk120.in",    120, "risk",  14, 2.5)
make("tests/synthetic/syn5_cost120.in",    120, "cost",  15, 1.1)
make("tests/synthetic/syn6_mixed500.in",   500, "mixed", 16, 2.0)
