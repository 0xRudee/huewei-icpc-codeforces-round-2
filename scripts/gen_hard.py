#!/usr/bin/env python3
"""Harder discriminative suite -> tests/hard/. Tight budgets (near hidden-order
cost), narrow intervals, denser DAG, overlapping S/R signals so the planted
order is no longer trivially unique-optimal. Hidden order still guarantees
a feasible solution exists (B >= its cost)."""
import os, random

def make(path, n, family, seed, budget_factor, width_div, edge_mult):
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
                S[i][j] = rng.uniform(75, 100) if succ_hidden.get(i) == j else rng.uniform(0, 70)
                R[i][j] = rng.uniform(0, 1)
            elif family == "risk":
                S[i][j] = rng.uniform(0, 100)
                R[i][j] = rng.uniform(0, 0.3) if succ_hidden.get(i) == j else rng.uniform(0.3, 1.0)
            elif family == "cost":
                S[i][j] = rng.uniform(0, 60); R[i][j] = rng.uniform(0, 0.5)
            else:
                S[i][j] = rng.uniform(0, 100); R[i][j] = rng.uniform(0, 1)
    edges = set(); target = min(n*edge_mult, n*(n-1)//2); tries = 0
    while len(edges) < target and tries < 20*target + 100:
        tries += 1
        a, b = rng.randrange(n), rng.randrange(n)
        if a >= b: continue
        edges.add((hidden[a], hidden[b]))
    edges = sorted(edges)
    width = max(1, n//width_div)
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
    fmt = lambda v: f"{v:.3f}".rstrip('0').rstrip('.')
    with open(path, "w") as f:
        f.write(f"{n} {L0} {B}\n")
        for i in range(n): f.write(f"{fmt(Q[i])} {O[i]} {pin[i]} {pout[i]}\n")
        for i in range(n): f.write(" ".join(fmt(v) for v in S[i]) + "\n")
        for i in range(n): f.write(" ".join(fmt(v) for v in R[i]) + "\n")
        f.write(f"{len(edges)}\n")
        for u, v in edges: f.write(f"{u+1} {v+1}\n")
        for l, r in intervals: f.write(f"{l} {r}\n")
    print(f"{path}: n={n} fam={family} M={len(edges)} bf={budget_factor} hiddenCost={cost_of(hidden)}")

os.makedirs("tests/hard", exist_ok=True)
make("tests/hard/hard1_mixed150.in", 150, "mixed", 21, 1.05, 8, 4)
make("tests/hard/hard2_mixed400.in", 400, "mixed", 22, 1.30, 6, 3)
make("tests/hard/hard3_gain150.in",  150, "gain",  23, 1.10, 8, 4)
make("tests/hard/hard4_risk150.in",  150, "risk",  24, 1.10, 8, 4)
make("tests/hard/hard5_cost200.in",  200, "cost",  25, 1.02, 8, 4)
make("tests/hard/hard6_mixed100.in", 100, "mixed", 26, 1.02, 10, 5)
