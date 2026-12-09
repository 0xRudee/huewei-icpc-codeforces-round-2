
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
