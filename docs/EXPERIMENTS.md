
Experiment log (append only)

Format: one row per version. Points are per local test from local_scorer.

Version	Date	Change	Mean	Total	Max ms	Valid	Decision
v1	2026-12-09	EDF init -> SA on cost until feasible -> SA on log-score (hard budget); insert+swap moves; full O(N) re-eval; fixed temp 3e-3..1e-5	~33.9	~848	4468	25/25	baseline
v2	2026-12-09	Window incremental eval; segment move/reversal; calibrated temp; budget penalty w=20; 4.2 s cutoff	?	?	?	?	UNTESTED — run and fill in
v1 per-test points (25 preliminary tests)
 1: 45.4459   2: 40.0655   3: 31.5247   4: 30.8807   5: 28.3738
 6: 33.5069   7: 32.0830   8: 38.8400   9: 27.9686  10: 28.9184
11: 44.8443  12: 26.6699  13: 24.8695  14: 42.6781  15: 39.6902
16: 35.2322  17: 30.9472  18: 28.1589  19: 37.8567  20: 29.2809
21: 40.0225  22: 28.0370  23: 28.2021  24: 47.1814  25: 26.5515

v1 runtimes were 3.2-4.5 s of the 5 s limit (too tight; v2 lowers the internal limit to 4.2 s).

Notes
Score ceiling per test is bounded by (Q+G)/U and e^-1 floors on the cost and risk factors, so the 24-47 spread is probably mostly instance families, not solution quality. Use the per-term breakdown to learn which term is limiting per family before investing in a lever.
Template for new entries
### vN — short title
- Hypothesis:
- Change:
- Result: mean / total / worst regressions
- Why it did or did not work:
- Decision: keep / reject

## Local loop 2026-12-09 (statement.pdf + v1/v2 added by human)

Setup: official local_scorer and the 25 preliminary instances are STILL missing locally.
Interim measurement: scripts/eval_local.py implements the statement exactly and
reproduces both statement sample scores (sample1 '2 1 3 4' = 14.07149,
sample2 '2 3 1' = 0.18363). Suites: tests/synthetic/ (6, via scripts/gen_synthetic.py)
and tests/hard/ (6, tighter budget/intervals/DAG, via scripts/gen_hard.py).
samples + synthetic = "suite S1" (8 tests). Run-to-run noise of v2 (same binary/seed,
timing-based schedule): total spread ~0.17 over hard-6, per-test up to 0.17.

### v2 — measurement fill-in (was UNTESTED above)
- Result (embedded official 25 in file header comments): mean 34.4578, total 861.4443, max 4203ms
  vs v1 mean 33.9132 total 847.8298 max 4468ms. Locally: S1 total 279.0873 vs v1 277.9653;
  hard-6 totals 189.17 / 189.00 (two runs). All valid, <=4.3s.
- Decision: KEEP — current best (only version proven on the official 25).

### v3 — reheating cycles restart-from-best (base v2)
- Hypothesis: 3 cooling cycles restarting from best beat one long anneal.
- Result: S1 279.1224 (+0.04 vs v2, 1 up / 4 down); hard-6 189.4124 (+0.24 vs v2 run1).
- Why: within run-to-run noise; intensification of same basin adds nothing measurable.
- Decision: REJECT as base (noise), though harmless.

### v4 — directed successor-insert moves (base v2)
- Hypothesis: inserting top-K (S - lambda*R) successors after their best predecessor
  improves G/E faster than uniform proposals. lambda = 0.002*(Q + 50(N-1)), K=8, 30% of moves.
- Result: S1 279.4227 (+0.34); hard-6 189.0648 (-0.10 vs v2 run1). All valid.
- Why: noise-level both ways; SA already finds good adjacencies.
- Decision: REJECT / NEEDS MORE DATA on official tests.

### v5 — deterministic insert/swap polish (base v2)
- Hypothesis: SA leaves improving local moves on the table; exhaustive first-improvement
  within distance 24 (monotone) will gain. SA shortened to 3.8s.
- Result: hard-6 189.1874 (v2: 189.00-189.17). Runtime ~3.82s: polish converged in ~20ms.
- Why: SA endpoint already local-optimal for single inserts/swaps at distance <=24.
- Decision: REJECT as standalone gain (but its machinery is reused by v6).

### v6 — window DP reorder (base v5)
- Hypothesis: optimal reorder of windows of 11 by subset DP (linearized objective
  alpha*S - 0.002*R - Cost/B, alpha=1/(Q+G); keep only if true objective improves)
  escapes the 1-move local optimum. SA to 3.3s, then DP + polish.
- Result: hard-6 189.5019 (+0.33..+0.50 vs v2 runs, 3 up / 2 down); S1-6 subset 264.5576
  vs v2 264.8322 (-0.27). Finished in ~3.3-3.5s (DP converges fast, time left unused).
- Why: small positive on hard, small negative on S1 — net noise; needs official-25 verdict.
- Decision: CANDIDATE — keep file, do not replace v2 until tested with official scorer.

### v7 — escape/intensify outer loop (base v6)
- Hypothesis: alternating 0.5s SA reheat bursts with DP/polish uses leftover time profitably.
- Result: S1+hard 203.0204 vs v6 203.7570 (-0.74; hard2 -0.68). All valid.
- Decision: REJECT.

### v8 — diversified restart (base v6)
- Hypothesis: after first basin (~2.6s), a randomized-EDF restart finds a better basin
  on plateau-prone tests (diagnostic: hard5 best at 2.08s, nothing after; hard2 best at 4.05s).
- Result: 203.1775 vs v6 203.7570 (-0.58; hard2 -0.34, hard1 -0.16). All valid.
- Why: stealing anneal time from basin 1 costs more than basin 2 returns.
- Decision: REJECT.

Diagnostics (2026-12-09): v2 instrumented copy — hard5: 16.1M tries, 29% valid, 184k accepts,
best at 2.08s; hard2: 9.3M tries, 51% valid, best at 4.05s. Unconstrained Smith cost/B is
0.40-0.79 vs solver 0.75-0.98, but Smith ignores precedence/intervals (tight in hard suite),
so most of that gap is infeasible. hard3 order is identical across all versions (effectively forced).
Next steps when official local_scorer + 25 instances arrive: run_all v2 vs v6, compare.py,
then revisit TEMP calibration / constrained-Smith start / chain moves on real families.
