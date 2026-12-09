#!/usr/bin/env python3
"""Edge-case instances for validation with the OFFICIAL local_scorer.
Every instance is guaranteed feasible (a hidden/planted valid order exists).
Not for ranking — validity, edge-behaviour and runtime only."""
import os, random

os.makedirs("tests/edge", exist_ok=True)
fmt = lambda v: (f"{v:.3f}").rstrip('0').rstrip('.')

def write(path, n, L0, B, agents, S, R, edges, intervals, note):
    with open(path, "w") as f:
        f.write(f"{n} {L0} {B}\n")
        for q, o, pin, pout in agents:
            f.write(f"{fmt(q)} {o} {pin} {pout}\n")
        for row in S: f.write(" ".join(fmt(x) for x in row) + "\n")
        for row in R: f.write(" ".join(fmt(x) for x in row) + "\n")
        f.write(f"{len(edges)}\n")
        for u, v in edges: f.write(f"{u+1} {v+1}\n")
        for l, r in intervals: f.write(f"{l} {r}\n")
    print(f"{path}: n={n} M={len(edges)} B={B}  # {note}")

def cost_of(order, L0, agents):
    pref, c = L0, 0
    for x in order:
        q, o, pin, pout = agents[x]
        c += pin * pref + pout * o
        pref += o
    return c

# 1) N = 1
write("tests/edge/edge_n1.in", 1, 100, 100000, [(50.0, 10, 5, 5)],
      [[0]], [[0]], [], [(1, 1)], "single agent")

# 2) N = 2 where only one order fits the budget (the huge-output agent must run last)
agents = [(10.0, 4, 1, 1), (5.0, 50000, 1, 1)]
S = [[0, 100], [100, 0]]; R = [[0, 0.5], [0.5, 0]]
L0 = 10
c_ab = cost_of([0, 1], L0, agents); c_ba = cost_of([1, 0], L0, agents)
B = c_ab  # AB fits exactly, BA over budget
write("tests/edge/edge_n2_tight.in", 2, L0, B, agents, S, R, [], [(1, 1), (2, 2)],
      f"N=2 only order 1,2 feasible+intervalled (costs AB={c_ab} BA={c_ba} B={B})")

# 3) fully forced order (intervals pin every agent) + precedence consistent with it
rng = random.Random(31); n = 40
perm = list(range(n)); rng.shuffle(perm)
agents = [(round(rng.uniform(0, 100), 3), rng.randint(0, 5000),
           rng.randint(1, 100), rng.randint(1, 100)) for _ in range(n)]
S = [[0.0 if i == j else round(rng.uniform(0, 100), 3) for j in range(n)] for i in range(n)]
R = [[0.0 if i == j else round(rng.uniform(0, 1), 3) for j in range(n)] for i in range(n)]
hpos = {a: k for k, a in enumerate(perm)}
edges = set()
while len(edges) < 120:
    a, b = rng.randrange(n), rng.randrange(n)
    if a == b: continue
    if hpos[a] > hpos[b]: a, b = b, a
    edges.add((a, b))
edges = sorted(edges)
intervals = [(hpos[i] + 1, hpos[i] + 1) for i in range(n)]
L0 = rng.randint(1, 100000)
write("tests/edge/edge_forced.in", n, L0, cost_of(perm, L0, agents),
      agents, S, R, edges, intervals, "intervals fix the exact order; B == its cost")

# 4) dense precedence (near-total order) with width-2 intervals
n = 60
perm = list(range(n)); rng.shuffle(perm)
agents = [(round(rng.uniform(0, 100), 3), rng.randint(0, 3000),
           rng.randint(1, 200), rng.randint(1, 200)) for _ in range(n)]
S = [[0.0 if i == j else round(rng.uniform(0, 100), 3) for j in range(n)] for i in range(n)]
R = [[0.0 if i == j else round(rng.uniform(0, 1), 3) for j in range(n)] for i in range(n)]
hpos = {a: k for k, a in enumerate(perm)}
edges = [(perm[k], perm[k + 1]) for k in range(n - 1)]
edges += [(perm[k], perm[k + 2]) for k in range(n - 2)]
intervals = [(max(1, hpos[i] + 1 - 1), min(n, hpos[i] + 1 + 1)) for i in range(n)]
L0 = rng.randint(1, 50000)
write("tests/edge/edge_dense_dag.in", n, L0,
      int(cost_of(perm, L0, agents) * 1.02), agents, S, R, sorted(set(edges)),
      intervals, "dense DAG (chain + skip-2), narrow intervals, B just above hidden cost")

# 5) very tight budget, wide intervals, cost-dominated
n = 100
perm = list(range(n)); rng.shuffle(perm)
agents = [(round(rng.uniform(0, 20), 3), rng.randint(0, 50000),
           max(1, int(rng.lognormvariate(4.0, 1.5))), rng.randint(1, 100)) for _ in range(n)]
S = [[0.0 if i == j else round(rng.uniform(0, 5), 3) for j in range(n)] for i in range(n)]
R = [[0.0 if i == j else round(rng.uniform(0, 0.1), 3) for j in range(n)] for i in range(n)]
L0 = rng.randint(1, 200000)
hidden_cost = cost_of(perm, L0, agents)
# Smith order cost as a lower bound reference
smith = sorted(range(n), key=lambda x: agents[x][1] / agents[x][2])
sm_cost = cost_of(smith, L0, agents)
B = max(hidden_cost, sm_cost)  # feasible by construction (perm), possibly also by Smith
edges = []
intervals = [(1, n)] * n
write("tests/edge/edge_tight_cost.in", n, L0, B, agents, S, R, edges, intervals,
      f"cost-dominated, B=max(hidden,{sm_cost}) tight vs hidden {hidden_cost}")

# 6) many precedence edges + randomized intervals (feasible by construction)
n = 120
perm = list(range(n)); rng.shuffle(perm)
agents = [(round(rng.uniform(0, 100), 3), rng.randint(0, 4000),
           rng.randint(1, 300), rng.randint(1, 300)) for _ in range(n)]
S = [[0.0 if i == j else round(rng.uniform(0, 100), 3) for j in range(n)] for i in range(n)]
R = [[0.0 if i == j else round(rng.uniform(0, 1), 3) for j in range(n)] for i in range(n)]
hpos = {a: k for k, a in enumerate(perm)}
edges = set()
while len(edges) < 900:
    a, b = rng.randrange(n), rng.randrange(n)
    if a == b: continue
    if hpos[a] > hpos[b]: a, b = b, a
    edges.add((a, b))
edges = sorted(edges)
intervals = [(max(1, hpos[i] + 1 - 10), min(n, hpos[i] + 1 + 10)) for i in range(n)]
L0 = rng.randint(1, 100000)
write("tests/edge/edge_wide_dag.in", n, L0,
      int(cost_of(perm, L0, agents) * 1.05), agents, S, R, edges, intervals,
      "900 precedence edges, width-21 intervals")
