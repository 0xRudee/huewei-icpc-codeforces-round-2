#!/usr/bin/env python3
"""Statement-exact local checker/scorer (interim substitute until official
local_scorer is available). Validates permutation/precedence/intervals/budget
and computes points + breakdown (quality, Cost/B, E, G) exactly per statement.

Cross-checked against statement samples: sample1 '2 1 3 4' -> 14.07149,
sample2 '2 3 1' -> 0.18363.

usage: python3 scripts/eval_local.py <solver_binary> <instance.in> [...]
       python3 scripts/eval_local.py --check <instance.in> <output.txt>
Writes out/results_<binname>.csv (test,valid,points,ms) like run_all.sh,
so scripts/compare.py works unchanged.
"""
import math, subprocess, sys, time, os, csv

def parse_instance(path):
    t = open(path).read().split()
    it = iter(t)
    n = int(next(it)); L0 = int(next(it)); B = int(next(it))
    agents = []
    for _ in range(n):
        agents.append((float(next(it)), int(next(it)), int(next(it)), int(next(it))))
    S = [[float(next(it)) for _ in range(n)] for _ in range(n)]
    R = [[float(next(it)) for _ in range(n)] for _ in range(n)]
    m = int(next(it))
    edges = [(int(next(it))-1, int(next(it))-1) for _ in range(m)]
    intervals = [(int(next(it)), int(next(it))) for _ in range(n)]
    return n, L0, B, agents, S, R, edges, intervals

def evaluate(path, out_tokens):
    n, L0, B, agents, S, R, edges, intervals = parse_instance(path)
    reasons = []
    if len(out_tokens) != n:
        return 0.0, 0, dict(valid=0, reason=f"len={len(out_tokens)}!={n}", breakdown="")
    perm = [int(x)-1 for x in out_tokens]
    if sorted(perm) != list(range(n)):
        return 0.0, 0, dict(valid=0, reason="not a permutation", breakdown="")
    pos = [0]*n
    for k, x in enumerate(perm): pos[x] = k+1  # 1-indexed for intervals
    for u, v in edges:
        if not pos[u] < pos[v]: reasons.append(f"prec {u+1}->{v+1}")
    for i, (l, r) in enumerate(intervals):
        if not (l <= pos[i] <= r): reasons.append(f"interval {i+1} pos={pos[i]} not in [{l},{r}]")
    pref = L0; cost = 0
    for x in perm:
        _, O, pin, pout = agents[x]
        cost += pin*pref + pout*O
        pref += O
    if cost > B: reasons.append(f"cost {cost} > B {B}")
    Q = sum(a[0] for a in agents)
    G = sum(S[perm[k]][perm[k+1]] for k in range(n-1))
    E = sum(R[perm[k]][perm[k+1]] for k in range(n-1))
    U = Q + 100*(n-1)
    qual = (Q+G)/U if U > 0 else 1.0
    pts = 100.0 * qual * math.exp(-cost/B) * math.exp(-0.002*E) if not reasons else 0.0
    bd = f"qual={qual:.4f} G={G:.2f} Cost/B={cost/B:.4f} E={E:.3f} cost={cost}"
    return pts, (0 if reasons else 1), dict(valid=0 if reasons else 1,
                                           reason="; ".join(reasons[:3]), breakdown=bd)

def main():
    args = sys.argv[1:]
    if args and args[0] == "--check":
        _, inst, outp = args[0], args[1], args[2]
        pts, valid, info = evaluate(inst, open(outp).read().split())
        print(f"valid={valid} points={pts:.5f} {info['breakdown']} {info['reason']}")
        return
    binary, instances = args[0], args[1:]
    ver = os.path.splitext(os.path.basename(binary))[0]
    os.makedirs("out", exist_ok=True)
    rows = []
    for inst in instances:
        name = os.path.splitext(os.path.basename(inst))[0]
        outp = f"out/{name}.{ver}.out"
        t0 = time.time()
        try:
            with open(inst) as f, open(outp, "w") as fo:
                subprocess.run([binary], stdin=f, stdout=fo, timeout=12, check=False)
            ms = int((time.time()-t0)*1000)
            pts, valid, info = evaluate(inst, open(outp).read().split())
        except subprocess.TimeoutExpired:
            ms, pts, valid, info = 12000, 0.0, 0, dict(breakdown="", reason="TIMEOUT")
        rows.append(dict(test=name, valid=valid, points=f"{pts:.6f}", ms=ms))
        print(f"{name} | {ms}ms | valid={valid} | points={pts:.5f} | {info['breakdown']} {info['reason']}")
    csvp = f"out/results_{ver}.csv"
    with open(csvp, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=["test", "valid", "points", "ms"]); w.writeheader(); w.writerows(rows)
    pts = [float(r["points"]) for r in rows]
    print(f"\nTESTS={len(rows)} MEAN={sum(pts)/max(1,len(pts)):.4f} TOTAL={sum(pts):.4f} "
          f"MAXMS={max(r['ms'] for r in rows)} INVALID={sum(1 for r in rows if r['valid']==0)} -> {csvp}")

if __name__ == "__main__":
    main()
