
Experiment log

Sources (new evaluation policy, 2026-12-09): the ONLY scores that exist are Codeforces
submission results pasted by the human into docs/results/<version>_cf.txt, recorded here
as [CF]. Local runs are recorded ONLY as [LOCAL] validity / runtime / sample-check
outcomes — local scores are never recorded as results and never rank heuristics.
Missing numbers are written "not measured" (never invented or back-filled).
Received so far: docs/results/v6_cf.txt, docs/results/v8_cf.txt, and v2_cf.txt (25 tests
each; v2 lines extracted verbatim from the comments at the end of the human-provided
solutions/solution_v2.cpp, confirmed by the human as its CF results).

Version	Date	Change	[CF] total	[CF] valid	Decision
v1	2026-12-09	EDF init -> SA on cost until feasible -> SA on log-score (hard budget); insert+swap moves; full O(N) re-eval; fixed temp 3e-3..1e-5	not measured (awaiting docs/results/v1_cf.txt)	not measured	Superseded by v2 (keeper, below)
v2	2026-12-09	Window incremental eval; segment move/reversal; calibrated temp; budget penalty w=20; 4.2 s cutoff	861.4443 [CF] (mean 34.4578, max 4203ms)	25/25 OK [CF]	KEEPER — highest [CF] total on record (v6 858.0665, v8 857.4250)
v3	2026-12-09	v2 + reheating cycles restart-from-best	not measured (not submitted)	not measured	Parked, unsubmitted
v4	2026-12-09	v2 + directed successor-insert moves (top-K by S - lambda*R)	not measured (not submitted)	not measured	Parked, unsubmitted
v5	2026-12-09	v2 + deterministic insert/swap polish (distance <=24, first-improvement)	not measured (not submitted)	not measured	Parked, unsubmitted
v6	2026-12-09	v5 + window-DP reorder (window 11, subset DP, keep only on true-objective improvement) + polish	858.0665 [CF] (mean 34.3227, max 3484ms)	25/25 OK [CF]	Submitted by human; beats v8 head-to-head but BELOW keeper v2 [CF] by 3.3778 — not promoted
v7	2026-12-09	v6 + SA-burst/DP outer loop	not measured (not submitted)	not measured	Parked, unsubmitted
v8	2026-12-09	v6 + diversified random-EDF restart basin	857.4250 [CF] (mean 34.2970, max 3546ms)	25/25 OK [CF]	Submitted by human; below v6 [CF], parked
v9	2026-12-09	v6 with anneal extended 3.3s -> 3.75s (DP budget ~0.3s)	859.4796 [CF] (mean 34.3792, max 3843ms)	25/25 OK [CF]	Submitted by human; beats v6/v8 [CF] but BELOW keeper v2 by 1.9646 — not promoted
v10	2026-12-09	keeper v2 + precedence-chain block moves (~15% of proposals)	860.7725 [CF] (mean 34.4309, max 4187ms)	25/25 OK [CF]	Submitted by human; closest challenger yet but BELOW keeper v2 by 0.6718 — not promoted
v11	2026-12-09	v2 with segment reversals removed (or-opt instead)	862.8232 [CF] (mean 34.5129, max 4062ms)	25/25 OK [CF]	NEW KEEPER — beats v2 [CF] by +1.3790 (16 better / 8 worse / 1 same)
v12	2026-12-09	v11 + directed successor-insert moves (~30%)	863.8436 [CF] (mean 34.5537, max 4156ms)	25/25 OK [CF]	NEW KEEPER — beats v11 [CF] by +1.0203 (13 better / 11 worse / 1 same)
v13	2026-12-09	v12 + cost-aware directed-successor ranking (adds -lam*O_x*pin_y/B)	862.9541 [CF] (mean 34.5182, max 4109ms)	25/25 OK [CF]	BELOW keeper v12 by 0.8894 — not promoted; hypothesis partially confirmed (#10 +0.4444)
v14	2026-12-09	v12 + budget-gated cost-aware ranking (v13 term only when EDF curCost/B > 0.90)	863.8509 [CF] (mean 34.5540, max 4187ms)	25/25 OK [CF]	NEW KEEPER by +0.0073 vs v12 — statistically a tie (<1 point = timing noise); #10 +0.5758 confirms the gate kept v13's targeted gain
v15	2026-12-09	keeper v14 + CPU-time budget (clock(), 4.2s CPU instead of 4.2s wall) — timer only, no heuristic change	861.2024 [CF] (mean 34.4481, max 4187ms)	25/25 OK [CF]	BELOW keeper v14 by 2.6485 — not promoted; clock() did NOT lengthen judge-reported runs (min still 1921ms), so it is not usable as a CPU meter there
v16	2026-12-09	keeper v14 + CPU budget via getrusage(RUSAGE_SELF) user+sys instead of clock()	COMPILE ERROR on CF (sys/resource.h missing)	not run	WITHDRAWN — violates standard-library-only rule; never executed on judge
v17	2026-12-09	v14 + fix directed successor-insert when y is before x (off-by-one window)	870.4996 [CF] (mean 34.8200, max 4015ms)	25/25 OK [CF]	NEW KEEPER — +6.6487 vs v14 (21 better / 3 worse / 1 same), far above noise; bug-fix hypothesis confirmed
v18	2026-12-09	keeper v17 + directed predecessor-insert moves (15%, complementary to successor-insert)	876.0219 [CF] (mean 35.0409, max 4171ms)	25/25 OK [CF]	NEW KEEPER — +5.5223 vs v17 (18 better / 6 worse / 1 same), far above noise; inbound directed moves confirmed
v19	2026-12-09	keeper v18 + feasibility-filtered topSucc/topPred (DAG reachability + propagated intervals)	879.2360 [CF] (mean 35.1694, max 4125ms)	25/25 OK [CF]	NEW KEEPER — +3.2141 vs v18 (14 better / 10 worse / 1 same), clears noise floor; filtering out impossible directed edges pays off
v20	2026-12-09	keeper v19 + O(1) incremental deltas, zero-copy early-exit validation, fast exp guard	885.3612 [CF] (mean 35.4144, max 4171ms)	25/25 OK [CF]	NEW KEEPER — +6.1252 vs v19 (21 better / 4 worse), far above noise; throughput rewrite confirmed
v21	2026-12-09	keeper v20 + throughput-only bundle: splitmix64 RNG, Lemire division-free bounded draws, interleaved float S/R matrices	885.7172 [CF] (mean 35.4287, max 4093ms)	25/25 OK [CF]	NEW KEEPER by +0.3560 vs v20 (13 better / 12 worse) — INSIDE the ~2.6 noise floor; kept only because it ties/betters v20 with less time and memory, not as evidence the bundle raised search quality
v22	2026-12-09	keeper v21 + directed-candidate retry: walk the rest of the same top-K succ/pred list instead of discarding the proposal at the first blocked candidate	884.2511 [CF] (mean 35.3700, max 4187ms)	25/25 OK [CF]	BELOW keeper v21 by 1.4661 (8 better / 16 worse / 1 same) — not promoted; also below v20 by 1.1101. Retry raises valid directed proposals but the lost generic proposals are worth more; move-mix shift toward directed is rejected
v23	2026-12-09	keeper v21 + two-stage cooling: keep the v21 fast cool down to T/avg=0.05, then slow 0.05->0.02 tail (mode 1 only)	886.5801 [CF] (mean 35.4632, max 4203ms)	25/25 OK [CF]	NEW KEEPER by +0.8629 vs v21 (15 better / 9 worse / 1 same) — inside the ~2.6 noise floor but positive; kept by total. Extends the v21 instrumentation finding that the sub-0.02 tail is frozen
v24	2026-12-09	keeper v23 + restart-from-best at frac 0.80: reset to the best feasible order and re-anneal 0.05->0.02 over the last 20% of mode 1	885.5814 [CF] (mean 35.4233, max 4187ms)	25/25 OK [CF]	BELOW keeper v23 by 0.9988 (11 better / 13 worse / 1 same) — not promoted; also -0.1359 vs v21. Restart cancels v23's tail gain, so the last 20% is doing fine polishing that the 0.05 reheat destroys; restarts rejected

Template for new entries
### vN — short title
- Hypothesis:
- Change:
- Expected to help / hurt (by family, by reasoning):
- Risk:
- [LOCAL] validity / runtime / sample-check outcome:
- [CF]: not measured, or per-test points pasted to docs/results/vN_cf.txt
- Decision: keeper / pending candidate / parked (only [CF] totals can promote a keeper)

### v1 — EDF + two-phase SA (baseline)
- Hypothesis: feasible EDF start, then SA first on cost, then on log-score with hard budget.
- Expected to help / hurt: general baseline; full O(N) re-evaluation limits tries/sec at large N.
- Risk: internal limit 4.5s is close to the 5s hard limit.
- [LOCAL] sample1/sample2 outputs valid; runtime ~4.5s (over the 4.2s internal target).
- [CF]: not measured (awaiting paste to docs/results/v1_cf.txt).

### v2 — window incremental SA (KEEPER)
- Hypothesis: window-delta evaluation (O(window) per move) plus segment moves and a
  calibrated temperature searches far more moves per second than v1.
- Expected to help / hurt: should help most at large N; budget-penalty annealing can cross
  the budget boundary during search but only feasible states are recorded as best.
- Risk: single cooling schedule may plateau; no large-neighbourhood intensification.
- [LOCAL] sample1/sample2 outputs valid and match statement targets (~14.07149 / ~0.18363);
  runtime ~4.2s; N=1 handled by early return. Validity/runtime confirmed on synthetic smoke
  instances only (no local scores recorded).
- [CF] (docs/results/v2_cf.txt): total 861.4443, mean 34.4578, max 4203ms, 25/25 OK.
  Keeper: highest [CF] total on record. v6 trails it by 3.3778 (better on 8 tests, worse
  on 16, identical on #20; worst v6 regressions vs v2: #10 -0.9872, #14 -0.7455, #23 -0.4277).
  v8 trails it by 4.0193 (better on 6, worse on 18, identical on #20).

### v3 — reheating cycles (parked, not a candidate)
- Hypothesis: restarting each cooling cycle from the best-so-far with halved start
  temperature intensifies the best basin better than one long anneal.
- Expected to help / hurt: may help plateau-prone instances; may hurt instances whose best
  appears late (less continuous annealing time).
- Risk: repeated calibration overhead; same-basin intensification may add nothing.
- [LOCAL] sample1/sample2 valid, match statement targets; runtime within 4.2s internal limit.
- [CF]: not measured (not submitted).

### v4 — directed successor-insert moves (parked, not a candidate)
- Hypothesis: inserting a top-K successor (by S - lambda*R) immediately after its best
  predecessor creates good adjacencies faster than uniform proposals.
- Expected to help / hurt: may help gain/risk-bound families; may hurt cost-bound families
  if cost effects are underweighted in successor choice.
- Risk: proposal diversity drops (30% directed moves).
- [LOCAL] sample1/sample2 valid, match statement targets; runtime within 4.2s internal limit.
- [CF]: not measured (not submitted).

### v5 — deterministic local polish (parked standalone; machinery reused in v6)
- Hypothesis: SA leaves improving single inserts/swaps unused; an exhaustive
  first-improvement scan within distance 24 from the best state is monotone and safe.
- Expected to help / hurt: small gains expected everywhere if SA plateaued above a local
  optimum; costs 0.4s of SA time (SA shortened to 3.8s).
- Risk: if SA already sits at such a local optimum, the scan finds nothing and the lost
  SA time is a net loss.
- [LOCAL] sample1/sample2 valid, match statement targets; runtime <= ~3.9s.
- [CF]: not measured (not submitted).

### v6 — window DP reorder (SOLE PENDING CANDIDATE)
- Hypothesis: optimally reordering windows of 11 agents by subset DP under the linearized
  objective alpha*S - 0.002*R - Cost/B (alpha = 1/(Q+G)), keeping a reorder only when the
  TRUE objective improves and cost stays in budget, escapes the 1-move local optimum that
  SA + v5 polish reach.
- Expected to help / hurt: should help gain/risk-bound families and windows containing
  precedence chains (moved together by the DP); may hurt families where the best solution
  appears late in annealing, because SA is shortened to 3.3s to reserve DP time.
- Risk: the SA-time loss is the only way v6 can finish below its own v2-style trajectory;
  the DP stage itself is monotone (true-objective check before applying). Linearization
  may conservatively miss some true improvements — safe direction.
- [LOCAL] sample1/sample2 valid, match statement targets; runtime ~3.3-3.5s (<=4.2s internal
  target); N=1 early return inherited from v2. Validity/runtime only — no local score recorded.
- [CF] (docs/results/v6_cf.txt, pasted by human): total 858.0665, mean 34.3227,
  max 3484ms, 25/25 OK. Head-to-head vs v8 [CF]: +0.6415 total (v6 better on 14 tests,
  worse on 10, identical on #20); worst v6 deficits vs v8 were outweighed by gains on
  #15 (+0.6199) and #6 (+0.6154) in v6's favour.
- Decision: v6 > v8 on [CF] but v6 does NOT beat keeper v2 [CF] (858.0665 vs 861.4443,
  -3.3778; 8 tests better, 16 worse, 1 identical). Not promoted. The DP stage is monotone
  given its starting state, so the deficit is attributable to the shortened 3.3s anneal —
  the exact risk noted before submission. Parked unless revisited with a full-length anneal.

### v7 — SA-burst/DP outer loop (parked, not a candidate)
- Hypothesis: alternating short SA reheat bursts with DP/polish uses time left over after
  DP convergence profitably.
- Expected to help / hurt: may help plateau-prone tests; may hurt late-improving tests.
- Risk: burst overhead and repeated DP passes consume search time.
- [LOCAL] sample1/sample2 valid, match statement targets; runtime within 4.2s internal limit.
- [CF]: not measured (not submitted).

### v8 — diversified restart basin (parked, not a candidate)
- Hypothesis: a second basin from a randomized-EDF start (random among top-3 urgent
  candidates) finds better optima on instances where the first anneal plateaus early.
- Expected to help / hurt: may help early-plateau instances; hurts late-improving instances
  by splitting the anneal budget across two basins.
- Risk: first basin gets roughly half the annealing time.
- [LOCAL] sample1/sample2 valid, match statement targets; runtime within 4.2s internal limit.
- [CF] (docs/results/v8_cf.txt, pasted by human): total 857.4250, mean 34.2970,
  max 3546ms, 25/25 OK. Below v6 [CF] by 0.6415 total (better on 10 tests, worse on 14,
  identical on #20; worst regressions vs v6: #15 -0.6199, #6 -0.6154, #25 -0.2758).
- Decision: parked. The diversified restart did not pay for its split anneal budget on the
  preliminary [CF] set (difference is small; treat <~1-2 points total as near-noise).

### v9 — v6 with longer anneal, shorter DP budget (SOLE PENDING CANDIDATE)
- Hypothesis: v6's [CF] deficit vs keeper v2 (-3.3778) came from truncating the anneal
  4.2s -> 3.3s, not from the DP (DP only accepts true-objective improvements). Giving SA
  3.75s and DP only the last ~0.3s should keep most DP gains while removing most of the
  SA-time loss.
- Expected to help / hurt: should help the tests where v6 lost most to v2 on [CF]
  (#10 -0.9872, #14 -0.7455, #23 -0.4277 vs v2) if those were SA-starved; may hurt
  instances where DP needs >0.3s to cover all windows (truncated pass now biases toward
  early windows; at N=500 a full pass is the most likely casualty).
- Risk: if v6's deficit was instead DP-stage variance or judge timing variance, v9 gains
  nothing and merely reproduces v6-minus-DP-time. DP truncation is safe (monotone applies).
- [LOCAL] compiles clean (-O2 -std=c++17 -Wall -Wextra); sample1/sample2 valid and match
  statement targets (~14.07149 / ~0.18363); N=1 edge case outputs "1" immediately; sample1
  runtime 3.76s (<=4.2s internal target); one synthetic smoke instance valid. No local
  scores used or recorded.
- [CF] (docs/results/v9_cf.txt, pasted by human): total 859.4796, mean 34.3792,
  max 3843ms, 25/25 OK. Vs keeper v2: -1.9646 (14 better / 10 worse / 1 identical #20;
  worst vs v2: #10 -0.8636, #14 -0.4406, #23 -0.4105). Vs v6: +1.4131 (16/8/1) — extending
  the anneal recovered ~42% of v6's deficit vs v2, supporting (not proving) the SA-time
  hypothesis; the remaining deficit is concentrated in #10/#14/#23.
- Decision: NOT promoted. Keeper remains v2 (861.4443 [CF]). v9 parked.

### v10 — precedence-chain block moves on keeper v2 (SOLE PENDING CANDIDATE)
- Hypothesis: in dense precedence DAGs, single-agent/segment moves are frequently blocked
  because the moved agent must stay between its preds and succs. Moving a whole
  precedence-linked chain (built by following successors within a short forward span,
  3-6 agents) as one contiguous block preserves internal precedence, passes validation
  more often, and jumps further than single inserts. Built on keeper v2 (not on v9,
  since all DP variants finished below v2 on [CF]).
- Expected to help / hurt: should help dense-DAG / narrow-interval families; may hurt
  sparse-DAG families slightly (15% of proposals diverted to block regrouping, which
  destroys and recreates adjacencies whose S/R values may be poor — SA acceptance decides).
- Risk: chain construction often fails to reach length >=2 in sparse DAGs (wasted draws);
  block regrouping can worsen G/E locally and rely on SA to reject/repair.
- [LOCAL] compiles clean (-O2 -std=c++17 -Wall -Wextra); sample1/sample2 valid and match
  statement targets (~14.07149 / ~0.18363); N=1 outputs "1"; sample1 runtime 4.20s (same
  profile as keeper v2, at the 4.2s internal limit); one synthetic smoke instance valid.
  No local scores used or recorded.
- [CF] (docs/results/v10_cf.txt, pasted by human): total 860.7725, mean 34.4309,
  max 4187ms, 25/25 OK. Vs keeper v2: -0.6718 (11 better / 13 worse / 1 identical #20;
  worst vs v2: #14 -0.4477, #6 -0.3609, #10 -0.3538; best vs v2: #24 +0.4582, #16 +0.3196).
  Vs v9: +1.2929. Closest challenger so far, but a sub-1-point single-run margin is
  within plausible run-to-run timing variance.
- Decision: NOT promoted (does not beat keeper's [CF] total). Keeper remains v2. Parked;
  chain moves neither clearly help nor clearly hurt at 15% proposal share on this set.

### v11 — no reversals, or-opt instead (SOLE PENDING CANDIDATE, autonomous mode)
- Hypothesis: S/R are asymmetric, so reversing a segment systematically replaces good
  directed adjacencies with their unrelated counterparts; reversal proposals (20% inside
  segment moves + a dedicated 15% branch in v2) mostly waste anneal evaluations. Removing
  all reversals and using order-preserving or-opt segment moves should search better paths.
- Expected to help / hurt: should help gain/risk-bound families (adjacency quality is the
  whole game there); may hurt instances where reversal was a useful escape reshuffle.
- Risk: reduced move diversity could increase local-optimum trapping; or-opt moves already
  exist in v2's segment branch, so the marginal change is the proposal mix, not new reach.
- [LOCAL] compiles clean (-O2 -std=c++17 -Wall -Wextra); sample1/sample2 valid and match
  statement targets (~14.07149 / ~0.18363); N=1 outputs "1"; sample1 runtime 4.20s (keeper
  v2 profile); one synthetic smoke instance valid. No local scores used or recorded.
- [CF] (docs/results/v11_cf.txt, pasted by human): total 862.8232, mean 34.5129,
  max 4062ms, 25/25 OK. Vs former keeper v2: +1.3790 (16 better / 8 worse / 1 identical #20;
  best gains: #10 +0.4814, #15 +0.3925, #1 +0.2611; worst: #4 -0.2749, #2 -0.2732).
  PROMOTED TO KEEPER (best [CF] total, no invalids). Note: autonomous agent submission was
  attempted first and blocked on access (no authenticated session); human submitted/pasted.

### v12 — directed successor-insert moves on keeper v11 (SOLE PENDING CANDIDATE)
- Hypothesis: directing 30% of proposals to insert a top-K successor (by S - lambda*R,
  lambda = 0.002*(Q + 50(N-1)), K=8) right after its best predecessor creates high-value
  adjacencies faster than uniform proposals. This lever (v4, on v2) was never CF-tested;
  now stacked on keeper v11 as a single change.
- Expected to help / hurt: should help gain/risk-bound families; may hurt cost-bound
  families (successor choice ignores position-dependent cost; also 30% fewer uniform moves).
- Risk: proposal diversity drops; lambda's G estimate (50/edge) may misweight S vs R on
  extreme families.
- [LOCAL] compiles clean (-O2 -std=c++17 -Wall -Wextra); sample1/sample2 valid and match
  statement targets (~14.07149 / ~0.18363); N=1 outputs "1"; sample1 runtime 4.20s;
  one synthetic smoke instance valid. No local scores used or recorded.
- [CF] (docs/results/v12_cf.txt, pasted by human): total 863.8436, mean 34.5537,
  max 4156ms, 25/25 OK. Vs v11: +1.0203 (13 better / 11 worse / 1 identical; best gains
  #23 +0.6977, #17 +0.4933, #6 +0.4168; worst #10 -0.5465, #1 -0.2827). PROMOTED TO KEEPER.
  The directed-move lever is validated on [CF]; its weak spot is cost-sensitive test #10.

### v13 — cost-aware directed-successor ranking on keeper v12 (SOLE PENDING CANDIDATE)
- Hypothesis: the exact objective per adjacency is S/(Q+G) - 0.002R - Cost/B, and appending
  y right after x adds ~pin_y*O_x to Cost. Ranking successors only by S - lambda*R (lambda
  ~ Q+G) ignores the cost term; adding -lambda*O_x*pin_y/B should stop directed moves from
  proposing costly adjacencies, fixing v12's cost-bound weakness (#10 lost -0.5465 vs v11).
- Expected to help / hurt: should help cost-bound families (large O x pin relative to B);
  may hurt gain-bound families where S genuinely outweighs the cost term (the term scales
  with lambda, so it is comparable by construction; risk is moderate misweighting when B
  is large and the term vanishes, which is correct behaviour).
- Risk: O_x*pin_y/B can be large relative to S in tight-budget tests, biasing the top-8
  lists toward cheap successors and losing collaboration gain there.
- [LOCAL] compiles clean (-O2 -std=c++17 -Wall -Wextra); sample1/sample2 valid and match
  statement targets; N=1 outputs "1"; sample1 runtime 4.20s; synthetic smoke instances valid
  (incl. a cost-family one). No local scores used or recorded.
- [CF] (docs/results/v13_cf.txt, pasted by human): total 862.9541, mean 34.5182,
  max 4109ms, 25/25 OK. Vs keeper v12: -0.8894 (12 better / 13 worse).
  HYPOTHESIS PARTIALLY CONFIRMED: the targeted cost test #10 improved +0.4444, but the
  cost term over-corrected on gain-bound tests (#6 -0.7447, #3 -0.3529, #17 -0.3438,
  #11 -0.2904). Global cost-aware successor bias costs too much collaboration gain.
- Decision: NOT promoted. Keeper remains v12 (863.8436 [CF]). Follow-up lever: gate the
  cost term on actual budget pressure instead of applying it globally.

### v14 — budget-gated cost-aware ranking on keeper v12 (SOLE PENDING CANDIDATE)
- Hypothesis: the v13 cost term is only useful when the budget actually binds. v13 applied
  it globally, fixing its target #10 (+0.4444) but over-correcting on gain-bound tests
  (#6 -0.7447, #3 -0.3529, #17 -0.3438). Gating it on measured budget pressure keeps v12's
  ranking on instances with slack and uses v13's ranking only when cost threatens.
  Gate: after setState(initialOrder()), costAware = curCost/B > 0.90 (EDF start cost).
- Expected to help / hurt: helps only if tight-budget tests show high EDF pressure, as #10
  appears to; leaves gain-bound tests byte-identical to v12 at the ranking level (cost term
  is exactly 0.0 when the gate is off). Could hurt tests that are budget-pressed at the EDF
  start yet still gain-dominated, where v12's ranking was better.
- Risk: EDF pressure is a proxy, not the judge's cost structure. Our cost-dominated edge
  instance has EDF pressure 0.45 even though B is tight vs the Smith order, so the gate can
  UNDER-trigger exactly on cost-bound families; conversely narrow-interval/forced-order
  instances sit at pressure 1.0 where topSucc moves are mostly invalid anyway (neutral).
  Threshold 0.90 is arbitrary; #10's actual EDF pressure is unknown.
- [LOCAL] patch incident (recorded for honesty): the first v14 attempt patched keeper v12
  as if it were v13, failed on the missing costTerm line before writing, so solution_v14.cpp
  was momentarily a pure v12 copy and the first validation pass was against v12, not this
  change. v14 was then rebuilt from v13 with the bool gate and revalidated from scratch.
- [LOCAL] final file: compiles clean (-O2 -std=c++17 -Wall -Wextra); scripts/validate.sh
  PASS — sample1 14.0714859355 / sample2 0.1836316438 exact, all tests/edge/*.in valid
  (including N=1, N=2 tight, forced, dense DAG, 900-edge DAG), max runtime 4204ms. Gate
  measured on local instances: sample1 0.753 OFF, sample2 0.997 ON, edge_dense_dag 0.980 ON,
  edge_forced 1.000 ON, edge_n2_tight 1.000 ON, edge_tight_cost 0.450 OFF, edge_wide_dag
  0.950 ON, syn1_mixed60 0.499 OFF, syn5_cost120 0.872 OFF. Local points not recorded as
  results. No change to the delta engine (verified exact on v12; v14 only changes topSucc).
- [CF] (docs/results/v14_cf.txt, pasted by human): total 863.8509, mean 34.5540,
  max 4187ms, 25/25 OK. Vs v12: +0.0073 (12 better / 12 worse / 1 same) — a tie within
  noise (<1 point total). The gate did its job where it was designed to: #10 improved
  +0.5758 vs v12 (v13 had +0.4444), while #6 recovered +0.1583 vs v12 (v13 had -0.7447).
- Key measurement insight from this paste: reported ms is CPU time, not wall time. Our
  solver stops at 4.2s WALL; on a preempted judge that can be only 1.2-1.9s CPU. The
  per-test score delta v14-v12 correlates r=0.649 with reported ms: the four worst-looking
  regressions (#4 1218ms, #18 1687ms, #19 1890ms, #8 1921ms) are exactly the most
  preempted runs, i.e. they got ~1/3 of the iterations. So a large part of per-test
  scatter (and of v13/v14 differences) is judge load, not heuristic quality.
- Decision: PROMOTED TO KEEPER (best [CF] total, no invalids), explicitly flagged as a
  statistical tie with v12. Next change targets the resource loss, not the heuristics.

### v15 — CPU-time budget on keeper v14 (SOLE PENDING CANDIDATE)
- Hypothesis: the judge's 5s limit is CPU time (Codeforces/Polygon measure processor time,
  and the reported ms < 4.2s prove it is not our wall clock). Our internal `elapsed()` uses
  steady_clock (wall), so when the judge deschedules the process we stop after only
  1.2-1.9s of CPU and run far fewer iterations. Using `clock()` (process CPU) with a 4.3s
  internal budget recovers those iterations, while staying 0.8s under the 5s CPU limit
  (still complying with our internal <=4.2s budget, now measured in CPU as the judge does).
  On an unloaded judge behaviour is unchanged (wall ~= CPU).
- Expected to help / hurt: should help every test that was previously preempted (short
  reported ms), i.e. exactly the low-ms tests where scores looked depressed; neutral on
  unloaded tests. Expected to hurt: nothing under CPU-limited judging; if the judge
  actually enforces a 5s WALL limit, the extra CPU could risk TLE on heavily preempted
  machines. Evidence against wall-limiting: our own wall self-stop at 4.2s would then
  produce ~4200ms on every test, but reports range 1218-4187ms.
- Risk: moderate TLE risk only if the runtime measure is wall; otherwise none. Also
  PHASE1_CAP semantics move from wall to CPU seconds (slightly more phase-1 work under
  preemption, bounded by the same 1.5s). Local wall can exceed 4.5s if this machine itself
  preempts us, while CPU stays <=4.2s; the 5s hard limit is CPU on the judge.
- [LOCAL] compiles clean (-O2 -std=c++17 -Wall -Wextra); scripts/validate.sh PASS, samples
  exact, all edge cases valid, wall 4203-4256ms (CPU 4.2s; local CPU ~= wall), under the
  script's 4.5s gate. Repeat sample1 runs: wall 4.21/4.35/4.21, user+sys 4.19-4.21.
  No heuristic/score change locally; no delta-engine change.
- [CF] (docs/results/v15_cf.txt, pasted by human): total 861.2024, mean 34.4481,
  max 4187ms, 25/25 OK. Vs v14: -2.6485 (10 better / 14 worse / 1 same; worst #23 -1.0551,
  #10 -0.9118). V15 IS HEURISTICALLY IDENTICAL TO V14 (one timer call changed), so this
  difference measures run-to-run noise plus whatever the timer changed.
- CRITICAL: v15's judge-reported times still vary down to 1921ms (#23), 2765ms (#11),
  2796ms (#15), 3000ms (#13). If the judge reported process CPU and clock() were process
  CPU, all v15 runs would report ~4.2s. They do not. So clock() on the judge does not act
  as a process-CPU meter (most consistent model: judge reports CPU-like time, clock()
  behaves like wall there). The CPU-time hypothesis is therefore UNSUPPORTED and v15 is
  treated as an approximate replicate of v14.
- Noise estimate: two runs of (near-)identical code total 863.8509 and 861.2024, i.e.
  ~2.6 points apart. Per-test v15-v14 deltas have std ~0.4. Local repeat measurement
  (v14, 4 runs on hard1/hard2/hard5/hard6, official scorer, no ranking use): per-instance
  spreads 0.06-0.38 points, 4-instance total spread 0.445. CF per-test noise is larger
  than local (preemption/iteration-count variation). Consequence: total differences
  below ~2.5 points are not reliable single-run evidence; earlier sub-1-point keeper
  orderings (v12/v14) are statistical ties.
- Decision: NOT promoted. Keeper remains v14 (863.8509 [CF], best total on record).
  Follow-up: one diagnostic timer attempt (getrusage) to determine whether a true
  process-CPU meter changes judge-reported times at all.

### v16 — getrusage CPU budget on keeper v14 (SOLE PENDING CANDIDATE)
- Hypothesis: v15 failed because clock() on the judge does not track process CPU (its
  reports still ranged down to 1.9s). getrusage(RUSAGE_SELF) reads the kernel's user+sys
  CPU accounting directly (a real syscall, not the libc clock() path). If judge-reported
  ms are CPU, v16 should make them uniformly ~4.2s and recover iterations on preempted
  runs; if they still vary, the judge is not reporting this process's CPU and the timing
  lever is dead for good.
- Expected to help / hurt: helps only if judge time is process CPU; then tests previously
  preempted to 1.2-1.9s get up to ~3x iterations. Neutral on unloaded tests. Hurts if the
  judge's limit is wall-clock: CPU 4.2 with preemption can push wall past 5s -> TLE risk.
  Evidence against wall-limit: v14/v15 self-stop at 4.2 wall but report 1.2-4.2, so the
  reported metric is not wall.
- Risk: TLE if the limit metric is wall; otherwise none. Also treats CPU seconds since
  process start (T0 no longer subtracted), a negligible difference.
- [LOCAL] compiles clean; scripts/validate.sh PASS; wall ~4.23s, CPU ~4.19s. Contention
  test (taskset core 0 shared with a busy loop): wall 8.47s, user+sys 4.19s, sample still
  exact — the CPU budget mechanism works locally. No heuristic or delta-engine change.
- [CF]: COMPILE ERROR. Judge toolchain does not provide sys/resource.h (G++ fatal error
  at include). This violates the project's standard-library-only rule, so v16 is withdrawn
  and was never run. No score exists. Lesson: POSIX headers are not allowed; the C++
  standard library has no process-CPU clock (clock() is the only candidate and v15 proved
  it ineffective here), so the timing lever is CLOSED. Keeper v14 stands.

### v17 — fix the directed successor-insert window on keeper v14 (SOLE PENDING CANDIDATE)
- Bug found while re-deriving the move: the directed branch picks anchor x at position
  dest-1 and successor y, then builds the window. When y is BEFORE x (p < dest), the old
  code used window [ordA[p+1..dest], y], which after removing y places it AFTER x's old
  successor z=ordA[dest], not after x. So for roughly half of all directed proposals the
  targeted x->y adjacency was never created; the move degenerated into "insert y after z".
  The p > dest branch already produced the correct adjacency.
- Fix: window [ordA[p+1..dest-1], y, ordA[dest]] — x ends at dest-2, y at dest-1 (x->y
  adjacent), z stays at dest (y->z). This is the one change.
- Hypothesis: the directed lever was validated on [CF] (v12 +1.02 vs v11) despite wasting
  ~half its proposals; making every directed proposal actually create the high-score
  adjacency should increase its yield (more accepted improving moves), improving G/E.
- Expected to help / hurt: should help families where high-S directed transitions matter
  (asymmetric gain/risk matrices); neutral where directed moves are mostly invalid
  (forced/narrow intervals); could hurt if the accidental "insert after z" behaviour was
  providing useful two-edge exploration, or if the now-greedier directed proposals reduce
  diversity. Directed share and ranking are unchanged, so the risk is bounded.
- Risk: moderate. It is a mechanical window fix, not a new heuristic; validity is checked
  by the same generic window validation. No effect on delta engine or timer.
- [LOCAL] compiles clean (-O2 -std=c++17 -Wall -Wextra); scripts/validate.sh PASS; samples
  exact (14.0714859355 / 0.1836316438); all tests/edge/*.in valid; max wall 4208ms.
  No local scores used for ranking.
- [CF] (docs/results/v17_cf.txt, pasted by human): total 870.4996, mean 34.8200,
  max 4015ms, 25/25 OK. Vs keeper v14: +6.6487 (21 better / 3 worse / 1 identical;
  worst #17 -0.2011, #24 -0.1200, #5 -0.0257). Best gains #23 +1.0550, #10 +1.0112,
  #19 +0.8673, #6 +0.6242, #2 +0.6051. HYPOTHESIS CONFIRMED and far above the ~2.6
  run-to-run noise floor: the off-by-one window fix made the validated directed lever
  actually create its target adjacency. This is the largest single improvement since
  v11, and the first one that is statistically unambiguous.
- Decision: PROMOTED TO KEEPER (870.4996 [CF]). The directed-insert family is now the
  dominant lever; next candidate extends it to the inbound side.

### v18 — directed predecessor inserts on keeper v17 (KEEPER)
- Motivation: v17 showed that creating the intended directed adjacency is powerful
  (+6.65). The existing move targets outbound edges (pick x, insert a top successor y
  after x). The symmetric neighborhood is untapped: pick y, insert a top predecessor x
  immediately before y (so the new adjacency is x->y, chosen for y's inbound quality).
- Implementation: build topPred[y] with the same score as topSucc, i.e.
  S[x][y] - lam*R[x][y] - (budget-gated) lam*O_x*pin_y/B, K=8. New branch with 15% of
  proposals; successor-insert keeps its 30% share, generic moves take the remainder
  (55%: insert-type 35.75%, swap 11%, or-opt 8.25%). Window rules: if x before y
  (p<j), new window [ordA[p+1..j-1], x, y]; if x after y (p>j), [x, ordA[j..p-1]];
  no-op when x is already immediately before y. Generic validation/deltas unchanged.
- Expected to help / hurt: should help asymmetric gain/risk families where good inbound
  edges are harder for the outbound move to find (it samples x uniformly); neutral on
  forced/narrow instances; may hurt if the 15% taken from generic exploration was worth
  more than the extra directed proposals (risk bounded, move mix still 55% generic).
- Risk: moderate. New move type can create different local optima; validity remains
  guaranteed by the generic window validator. No timer/delta-engine change.
- [LOCAL] compiles clean (-O2 -std=c++17 -Wall -Wextra); scripts/validate.sh PASS;
  samples exact (14.0714859355 / 0.1836316438); all tests/edge/*.in valid; max wall
  4204ms (re-verified 4208ms). Independent window simulation over 20,000 random cases: predecessor move
  creates the intended x->y adjacency 15,068/15,068 times (0 misses), including the
  p<j and p>j branches. No local scores used for ranking.
- [CF] (docs/results/v18_cf.txt, pasted by human): total 876.0219, mean 35.0409,
  max 4171ms, 25/25 OK. Vs keeper v17: +5.5223 (18 better / 6 worse / 1 identical #20;
  worst vs v17: #3 -0.5045, #12 -0.2034, #1 -0.1277 [1140ms preempted]). Best gains:
  #23 +1.2187, #10 +1.1867, #15 +0.7633, #6 +0.5922, #4 +0.4187. HYPOTHESIS CONFIRMED
  well above the ~2.6 run-to-run noise floor: inbound directed moves added +5.52 on top
  of v17's +6.65 (+12.17 combined over v14).
- Decision: PROMOTED TO KEEPER (876.0219 [CF]).

### v19 — feasibility-filtered topSucc/topPred on keeper v18 (KEEPER)
- Hypothesis: in v18, 60-82% of topSucc/topPred slots on synthetic/hard DAG+interval
  instances were permanently impossible (y ancestor of x, intermediate DAG node strictly
  between x and y, or disjoint [lo[x]+1, hi[x]+1] vs [lo[y], hi[y]]), causing ~95%
  validation failures on directed proposals and leaving ~15-20% of agents with zero
  valid directed partners. Filtering topSucc[x] and topPred[y] to adjacency-feasible
  pairs (adjOk[x][y] via DAG reachability + propagated intervals, plus per-node empty()
  guards in tryMove) increases valid directed proposals ~4-11x while preserving all
  genuinely reachable adjacencies.
- Change: propagate lo[]/hi[] across the DAG once at startup, precompute reach/reachRev
  bitsets and adjOk[x][y], build topSucc[x]/topPred[y] only over adjOk[x][y]==true, and
  check vec.empty() on the chosen anchor instead of !topPred[0].empty()/!topSucc[0].empty().
- Expected to help / hurt: should help instances with non-trivial DAGs and/or position
  intervals (fewer wasted directed draws, more reachable high-S/low-R adjacencies);
  neutral when M=0 and intervals are [1,N] (adjOk is all pairs x!=y) or on forced orders
  (unique valid order). Low risk of hurt if the higher effective share of valid directed
  moves (~45-58% of valid moves vs ~14% in v18) reduces generic exploration slightly.
- Risk: low. Soundness verified on 500 random DAG+interval instances (26,446/26,446
  true adjacent pairs preserved). Startup prep (incl. input parse) is ~96ms at N=500.
- [LOCAL] compiles clean with -O2 -std=c++17 -Wall -Wextra and -std=c++20 -Wall -Wextra;
  scripts/validate.sh PASS (8/8 valid; sample1 14.0714859355, sample2 0.1836316438; max
  4208ms); N=400 (hard2) and N=500 (syn6) valid under ./local_scorer; incremental delta
  cross-check against setState shows zero drift across all edge cases + N=500.
  Diagnostic 1s move stats on hard1..6 & syn6: valid directed proposals jumped 3.7-11.4x
  (e.g. hard1 topSucc 4.9% -> 28.7%, topPred 4.8% -> 28.2%). No local scores used to rank.
- [CF] (docs/results/v19_cf.txt, pasted by human): total 879.2360, mean 35.1694,
  max 4125ms, 25/25 OK. Vs keeper v18: +3.2141 (14 better / 10 worse / 1 identical #20;
  worst vs v18: #10 -0.3124, #23 -0.1426, #4 -0.1336). Best gains: #1 +0.6496 [v18 was
  1140ms], #22 +0.4226, #14 +0.4203, #18 +0.4125, #17 +0.4020, #3 +0.3991. HYPOTHESIS
  CONFIRMED above the ~2.6 noise floor (+15.39 total since v14!).
- Decision: PROMOTED TO KEEPER (879.2360 [CF]).

### v20 — O(1) deltas, zero-copy early-exit validation, and fast exp guard on keeper v19 (KEEPER)
- Hypothesis: profiling v19 on hard1..6 and syn6 showed ~73% of proposals fail validation
  (avg failed window 19-87) after copying wbuf, setting/reverting npos across the window,
  and scanning all preds/succs; and the 96% SA-rejected valid moves still scanned full
  windows for dC and S/R matrix lookups plus called exp() on deeply negative deltas.
  Replacing full-window validation/deltas with direction-aware O(deg) checks (only the
  flipped seg/block pairs), O(1) boundary S/R and prefO/prefPin deltas, deferred array
  mutation to commitMove(), and an exp cutoff (d * invT > -25) increases evaluation
  throughput 1.5-2.3x with identical per-iteration search behaviour, giving deeper
  cooling-tail convergence and resilience to judge preemption (especially at large N).
- Change: bundled throughput rewrite of tryMove/commitMove (plus prefPin[] and invT
  exp guard): checkShiftFwd/checkShiftBwd + swap check without wbuf/npos; O(1) dC/dG/dE;
  memmove/posA/prefO/prefPin updates only in commitMove(). Same heuristic, seed, move
  mix, and schedules as keeper v19.
- Expected to help / hurt: should help all families where SA benefits from 1.5-2.3x more
  iterations, especially large-N (400-500) and preempted runs; neutral on tiny/forced
  instances. No heuristic downside expected (bit-exact per-iteration equivalence verified).
- Risk: low. Potential delta/index bug ruled out by bit-exact equivalence and delta checks.
- [LOCAL] compiles clean with -O2 -std=c++17 -Wall -Wextra and -std=c++20 -Wall -Wextra;
  scripts/validate.sh PASS (8/8 valid; sample1 14.0714859355, sample2 0.1836316438; max
  4208ms); hard2_mixed400 (N=400) and syn6_mixed500 (N=500) valid under ./local_scorer;
  delta cross-check against setState() shows zero drift across all edge, hard1..6, and
  syn6_mixed500 instances; fixed-50k-iter equivalence test (without -25 guard) matches
  v19 bit-for-bit on 14/14 instances (samples, edge, hard1..6); 1s throughput vs v19:
  valid evals/sec +52% on hard1 (1.54M->2.34M), +128% on hard2 (1.33M->3.03M), +75% on
  hard5 (1.51M->2.64M), +87% on syn6 (1.24M->2.32M). No local scores used to rank.
- [CF] (docs/results/v20_cf.txt, pasted by human): total 885.3612, mean 35.4144,
  max 4171ms, 25/25 OK. Vs keeper v19: +6.1252 (21 better / 4 worse; worst #7 -0.0284,
  #17 -0.0275, #14 -0.0239, #20 -0.0197; best #10 +1.1942, #23 +0.8926, #6 +0.6653,
  #3 +0.6105, #2 +0.3797). HYPOTHESIS CONFIRMED, far above the ~2.6 noise floor: the
  throughput rewrite bought real score with no invalid tests. Note the pattern: the
  gains concentrate on the same hard/cost/risk tests that improved with v17-v19, and
  the handful of regressions are tiny (<0.03).
- Decision: PROMOTED TO KEEPER (885.3612 [CF]). No pending candidate yet; next change
  chosen from this result.

### v21 — throughput-only RNG + matrix bundle on keeper v20 (PENDING CANDIDATE)
- Hypothesis: v20 showed that extra proposals per second convert directly into score
  (1.5-2.3x throughput -> +6.13 [CF]). Remaining per-iteration cost is dominated by
  tryMove() (~93% by gprof on hard2): mt19937_64 plus variable-divisor `%` draws were
  ~15-20%, and S/R were two separate double matrices (4 MB, random pair accesses).
  Replacing the engine with splitmix64, mapping every bounded draw with Lemire's
  multiply-shift (no integer division), and storing S/R as interleaved floats (2 MB,
  one cache line per pair) should recover another ~1.45-1.55x iterations with the same
  heuristic, seed, move mix, lists, and temperature schedule.
- Change: mt19937_64 -> splitmix64 (same seed 712367) with `rnd(k)` via 128-bit
  multiply-shift; `rng()%k` -> `rnd(k)` and `rng()&1` -> `rng64()&1` everywhere;
  `double S[][], R[][]` -> `struct SRPair { float s, r; } MX[][]` (interleaved), input
  parsed with the same strtod then rounded to float; all delta formulas unchanged and
  still accumulated in double. No move probabilities, top-K lists, phase caps, penalty,
  or schedule were touched.
- Expected to help / hurt: should help every family by sample count, as v20 did; largest
  expected effect at N=400-500 where per-iteration memory traffic is highest. Needing no
  validity margin, tiny/forced instances should be neutral. Potential downside only from
  the changed random stream (a fixed seed can be locally unlucky) and float rounding.
- Risk: low for validity (constraints/cost are integer-exact; S/R only affect the
  objective). Float pair error is ~1e-5 absolute on S<=100 and ~1e-8 on R<=1, far below
  the SA acceptance scale and irrelevant to the judge's double-precision score. Delta
  algebra uses the same float entries, so accumulated curG/curE cannot drift materially.
- [LOCAL] compiles clean with -O2 -std=c++17 -Wall -Wextra and -std=c++20 -Wall -Wextra;
  scripts/validate.sh PASS (10/10 valid: samples, 6 edge cases, hard2_mixed400,
  syn6_mixed500; sample1 14.0714859355, sample2 0.1836316438; max wall 4214ms). Delta
  cross-check after every commit on hard1/hard2/hard5/syn6: curCost and prefO/prefPin
  exact, curG/curE within 1e-3 of a full recompute (summation-order only), no abort.
  Throughput at the real 4.2 s budget, pinned to one CPU: hard2 37.9-39.3M -> 57.4-58.0M
  iterations (+47-51%), syn6 27.9-31.7M -> 42.8-45.7M (+35-64%). No local scores used
  to rank or tune; 1.2 s runs are too noisy on this loaded host, so 4.2 s paired runs
  were used for the throughput measurement only.
- [CF] (docs/results/v21_cf.txt, pasted by human): total 885.7172, mean 35.4287,
  max 4093ms, 25/25 OK. Vs keeper v20: +0.3560 (13 better / 12 worse; worst #19 -0.3011,
  #3 -0.2045, #12 -0.1763, #10 -0.1473, #4 -0.1074; best #17 +0.3165, #14 +0.3073,
  #1 +0.2148, #16 +0.1900, #15 +0.1705). The paired 1.45-1.55x iteration gain produced
  only a noise-level score change: throughput is now saturated (cf. v20's 1.5-2.3x ->
  +6.13). Time/memory are lower (max 4093ms, 2-5MB vs 4171ms, 4-7MB).
- Decision: PROMOTED TO KEEPER (885.7172 [CF]) strictly by total, with the explicit
  caveat that +0.356 is within noise; v20 and v21 are effectively tied. The next change
  must improve search quality, not iteration count.

### v22 — directed-candidate retry on keeper v21 (PENDING CANDIDATE)
- Hypothesis: v21 proved raw throughput is saturated (+0.36 [CF], inside the ~2.6 noise
  floor), while v20/v21 branch diagnostics showed the directed successor/predecessor
  inserts are the productive moves but only ~25-35% pass the state-dependent window
  check. The old branch picked one random top-K candidate and discarded the whole
  proposal when that candidate was blocked, even though other candidates in the same
  list were often insertable from the current state. Retrying the list should raise the
  number of valid directed proposals per second and shift search effort toward the
  neighborhood that produced the v17-v19 gains.
- Change: in both directed branches, draw a random cyclic start in topSucc[x] /
  topPred[y], then try candidates in that order and use the first that passes
  checkShiftFwd/Bwd (at most K=8 tries; skip anchors already adjacent). No change to
  list ranking, move shares, temperature schedule, seed, delta formulas or commit code.
- Expected to help / hurt: should help gain/risk/mixed families by making directed
  proposals conditionally valid instead of random-and-often-invalid; neutral on forced
  orders. The cost is that the extra checks reduce total proposals (generic exploration
  loses 0-41%), so cost-dominated families that rely on generic insertions could lose
  more than they gain. Risk of a worse balance on cost-family tests; validity unchanged.
- Risk: low for correctness (same checks and deltas; only the candidate choice changes).
  The random cyclic scan picks the first feasible candidate rather than a uniform one,
  but every candidate is still from the same top-K high-quality list.
- [LOCAL] compiles clean with -O2 -std=c++17 -Wall -Wextra and -std=c++20 -Wall -Wextra;
  scripts/validate.sh PASS (10/10 valid: samples exact 14.0714859355 / 0.1836316438,
  6 edge cases, hard2_mixed400, syn6_mixed500; max wall 4211ms). Diagnostic cap sweep
  at the real 4.2 s budget (counts only, no local scores): valid directed proposals per
  run on hard2 = 6.13M (cap 1), 8.56M (2), 9.77M (4), 12.69M (8), with total iterations
  57.4M/45.4M/33.8M/33.7M; on syn6 = 5.90M/7.79M/10.56M/11.68M with 49.4M/42.0M/35.4M/
  30.1M. Cap 8 chosen: it is +30% valid directed vs cap 4 on hard2 at equal iterations,
  and +11% on syn6 for 15% fewer iterations. No local scores used to rank or tune.
- [CF] (docs/results/v22_cf.txt, pasted by human): total 884.2511, mean 35.3700,
  max 4187ms, 25/25 OK. Vs keeper v21: -1.4661 (8 better / 16 worse / 1 identical #20;
  worst #3 -0.7345, #4 -0.3163, #9 -0.2395, #23 -0.2173, #16 -0.1970, #6 -0.1827;
  best #19 +0.4129, #2 +0.1733, #18 +0.1428, #15 +0.0517). The change is within the
  ~2.6 noise floor but the sign is negative, and v22 is also -1.1101 below v20.
  Interpretation: simply increasing the valid-directed share is not enough; the generic
  proposals that were displaced carry exploration value (especially on #3/#4/#9/#23).
- Decision: NOT PROMOTED (884.2511 [CF]). Keeper remains v21 (885.7172 [CF]). The
  directed-share rebalance idea is now rejected in this form; a future directed change
  must keep the generic proposal budget intact.

### v23 — two-stage cooling on keeper v21 (PENDING CANDIDATE)
- Hypothesis: v21 time-decile diagnostics and last-best instrumentation show the search
  is effectively done by ~60-70% of the run. On hard2 the acceptance rate falls from
  ~22.7% (first decile) to ~0.06-0.12% by the 0.05-0.03 band and ~0.01% below T/avg=0.02;
  every recorded final best update on hard1/hard2/hard5/syn6 happened at T/avg 0.023-0.045,
  and no test recorded a new best while cooling below ~0.02. The default geometric
  0.5->0.01 schedule still spends the last ~20% of the budget in that frozen sub-0.02
  band. Reclaiming it for a slower 0.05->0.02 tail should keep the chain in the band where
  improvements actually occur.
- Change: TEMP_START_F remains 0.5 and the pre-knee cooling is exactly the v21 geometric
  0.5->0.01, so the first ~59% of the score-search phase is bit-identical to v21. After
  T/avg=0.05 the mode-1 temperature follows a slower 0.05->0.02 cool over the remaining
  time. Mode 0 (cost feasibility) keeps the v21 schedule unchanged. Move mix, top-K lists,
  seed, delta formulas, penalty and commit code untouched.
- Expected to help / hurt: should help the hard/mixed families whose final refinement
  happens in the 0.02-0.05 band (the same families that carried v20/v21 gains); the
  pre-knee best cannot be lost because best-so-far is monotone. It can only hurt tests
  whose improvement would have come from a sub-0.02 deep-freeze descent, which the v21
  instrumentation did not observe on hard1/hard2/hard5/syn6.
- Risk: low for correctness (schedule only; validity is unaffected). The tail is warmer,
  so the final state may be slightly less polished, but the output is best-so-far, not the
  final state. Single-run last-best instrumentation is noisy and mixed: vs v21, the knee
  run's last-best fraction was later on hard2 (0.671 vs 0.657), earlier on syn6 (0.721 vs
  0.782), and earlier on hard5/hard1 (0.501/0.440 vs 0.617/0.631); tail80 bests were 0 on
  all four. Treat the local timing evidence as weak and let [CF] decide.
- [LOCAL] compiles clean with -O2 -std=c++17 -Wall -Wextra and -std=c++20 -Wall -Wextra;
  scripts/validate.sh PASS (10/10 valid: samples exact 14.0714859355 / 0.1836316438,
  6 edge cases, hard2_mixed400, syn6_mixed500; max wall 4203ms). No local scores used to
  rank or tune the schedule.
- [CF] (docs/results/v23_cf.txt, pasted by human): total 886.5801, mean 35.4632,
  max 4203ms, 25/25 OK. Vs keeper v21: +0.8629 (15 better / 9 worse / 1 identical #20;
  worst #16 -0.2398, #14 -0.1866, #22 -0.1259, #10 -0.1205, #4 -0.0936, #23 -0.0720;
  best #19 +0.4565, #3 +0.3382, #11 +0.1955, #18 +0.1546, #24 +0.1418, #9 +0.1379).
  Also +1.2189 vs v20 and +2.3290 vs v22. The sign agrees with the instrumentation (the
  sub-0.02 time was not useful, the 0.02-0.05 band is), but +0.86 is still inside the
  ~2.6 noise floor: promote by total, not as proof.
- Decision: PROMOTED TO KEEPER (886.5801 [CF]) by total, with the same noise caveat as
  v21. v24 extends the tail insight: restart from best for the last 20%.

### v24 — restart-from-best for the dead tail on keeper v23 (PENDING CANDIDATE)
- Hypothesis: v23 instrumentation shows no best update after ~75-80% of the run on
  hard1/hard2/hard5/syn6 (last best fractions 0.44-0.72; tail80 = 0), so the final 20% of
  the trajectory is dead weight. Resetting to the best feasible order and running a second
  0.05->0.02 cool for that 20% turns the dead time into a second intensification pass
  around the best basin. best-so-far and bestOrd are never reset, so a pre-restart
  improvement stays the output floor: the restart can only add a better order, unless the
  original trajectory would have improved in its last 20% (not observed).
- Change: mode 1 only; when frac >= 0.80 and haveBest, setState(bestOrd), recompute curF,
  then follow a geometric 0.05->0.02 (x avg) cool over [0.80, 1.0] instead of the v23 knee
  continuation. Mode 0 schedule unchanged; ranking, move mix, seed, deltas, lists, penalty
  and commit code unchanged.
- Expected to help / hurt: should help the hard/mixed families whose answer is refined in
  the 0.02-0.05 band (the families that carried v23's +0.86); neutral on tiny/forced
  tests. Downside only if a test's best would have appeared in the last 20% of the v23
  trajectory (instrumentation says none on hard1/hard2/hard5/syn6).
- Risk: low for validity (the restart only uses a stored feasible best; if haveBest is
  false it is skipped). The restart reheats to 0.05*avg, so the final state is less
  locally polished, but the output is best-so-far.
- [LOCAL] compiles clean with -O2 -std=c++17 -Wall -Wextra and -std=c++20 -Wall -Wextra;
  scripts/validate.sh PASS (10/10 valid: samples exact 14.0714859355 / 0.1836316438,
  6 edge cases, hard2_mixed400, syn6_mixed500; max wall 4207ms). Instrumented build:
  restart triggers at frac=0.8000 on hard2/syn6/hard5; post-restart curF equals the stored
  bestObj to ~1e-8 (summation order), no decrease; the second pass records 3/23/5 new
  bests respectively. No local scores used to rank/tune.
- [CF] (docs/results/v24_cf.txt, pasted by human): total 885.5814, mean 35.4233,
  max 4187ms, 25/25 OK. Vs keeper v23: -0.9988 (11 better / 13 worse / 1 identical #20;
  worst #3 -0.7955, #6 -0.2992, #2 -0.1895, #17 -0.1236, #19 -0.1085; best #14 +0.2250,
  #15 +0.1259, #1 +0.1253, #16 +0.0809). Vs v21: -0.1359 (14 better / 10 worse / 1 same).
  Interpretation: the restart cancels v23's tail gain almost exactly. The last 20% is not
  dead on the CF set — it is where the v23 knee does its fine polishing, and the 0.05
  reheat plus state reset destroys that. Consistent with the earlier v3/v8 restart
  rejections.
- Decision: NOT PROMOTED (885.5814 [CF]). Keeper remains v23 (886.5801 [CF]). The
  restart-from-best mechanism is rejected in this form.

Notes
- [LOCAL] 2026-12-09: official scorer source received (docs/local_scorer.cpp), installed at
  files/local_scorer.cpp and built ./local_scorer. It reproduces the statement samples
  exactly (14.0714859355 / 0.1836316438). scripts/run_all.sh parsing adapted to its real
  format ("valid: yes|no", "points: <value>", exit 1 on invalid). Official instances are
  still absent, so local scores remain non-ranking per policy.
- tests/synthetic/ and tests/hard/ remain only as validity/smoke instance sets. Per policy,
  no local scores from them are recorded or used to rank, tune, accept, or reject anything.
- [CF] status: v2, v6, v8, v9, v10, v11, v12, v13, v14, v15, v17, v18, v19, v20, v21,
  v22, v23, v24 pasted (25/25 OK each; v16 compile error, never ran). Totals: v23
  886.5801 (CURRENT KEEPER) > v21 885.7172 > v24 885.5814 > v20 885.3612 > v22 884.2511 >
  v19 879.2360 > v18 876.0219 > v17 870.4996 > v14 863.8509 > v12 863.8436 > v13 862.9541 >
  v11 862.8232 > v2 861.4443 > v15 861.2024 > v10 860.7725 > v9 859.4796 > v6 858.0665 >
  v8 857.4250. Keeper progression: v2 861.44 -> v11 862.82 (no reversals) -> v12 863.84
  (directed moves) -> v17 870.50 (directed window bug fix) -> v18 876.02 (predecessor
  inserts) -> v19 879.24 (feasibility-filtered directed lists) -> v20 885.36 (O(1) deltas +
  zero-copy validation + exp guard) -> v21 885.72 (faster RNG + float S/R; +0.36, inside
  noise) -> v23 886.58 (two-stage cooling; +0.86, inside noise but positive). Every keeper
  step v17-v20 was above the noise floor; v21 and v23 are above their predecessor by small
  amounts that the noise policy treats as inconclusive.
  Noise policy: two runs of near-identical code differed by ~2.6 total, so single-run total
  differences below ~2.5 points are treated as inconclusive.
  Pending candidate: none. Keeper v23 (886.5801 [CF]). v22 (directed retry) rejected at
  884.2511 [CF]; v24 (restart-from-best) rejected at 885.5814 [CF], confirming the last
  20% carries fine polishing and must not be reheated or restarted.
  Autonomous mode (human, 2026-12-09): agent builds next candidate from [CF] evidence,
  validates/times it, submits it itself, and records the verdict when available.
