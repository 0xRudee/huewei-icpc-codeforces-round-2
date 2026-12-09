
Improvement backlog (highest expected value first)

Status: [ ] todo [~] in progress [x] done [-] rejected

A. Measurement (do first)
[x] Per-test breakdown: scripts/eval_local.py prints (Q+G)/U, Cost/B, E, G (statement-exact, interim until official scorer).
[x] Noise measurement: v2 rerun spread ~0.17 total on hard-6 (timing-based schedule); seed variation still TODO.
[x] Time-to-best: hard5 best at 2.08s, hard2 at 4.05s (instrumented v2 copy, 2026-12-09).
B. Search quality
[~] Calibrate and tune TEMP_START_F, TEMP_END_F (try 0.2/0.005, 0.5/0.01, 1.0/0.02). (v2 uses 0.5/0.01 of avg|delta|.)
[x] Two-stage cooling (v23): keep the v21 fast cool to T/avg=0.05, then a slow 0.05->0.02 tail (mode 1 only). CF 886.5801, +0.86 vs v21 (within noise but positive); kept. Confirms the sub-0.02 tail is dead time.
[~] Restart-from-best in the dead tail (v24): at frac 0.80 reset to the best feasible order and re-anneal 0.05->0.02 over the last 20%; best-so-far is never reset. Instrumented second pass finds 3/23/5 new bests on hard2/syn6/hard5; pending CF.
[-] Reheating / restarts from the best solution: tested v3 (3 cycles) and v7 (bursts+DP loop) — noise / worse. Rejected. (v24 is a narrower variant: one restart only in the measured-dead last 20%, not a cycle from the start.)
[-] Diversified random-EDF restart: tested v8 — worse (steals anneal time).
[ ] Or-opt of chains that respect precedence (move a whole DAG chain as one unit). (Segment moves exist in v2; true chain move still TODO.)
[ ] Or-2opt / 3-opt segment variants for the directed S/R matrices (no free reversal: both S and R are asymmetric).
[ ] Lin-Kernighan style ejection chains for the path-TSP part (G and E).
[ ] Adaptive move probabilities (reward moves that produce accepted improvements).
[-] Rebalance proposal shares toward directed (45% -> 60%): v22 showed that increasing the valid-directed share at the expense of generic proposals loses score. Rejected; keep the generic exploration budget.
[-] Directed-candidate retry (v22): +59-107% valid directed proposals but CF 884.2511, below v21 by 1.47; the displaced generic proposals were worth more. Rejected.
[x] Final deterministic hill-climb: v5 first-improvement inserts/swaps dist<=24 — SA already local-optimal there (no gain alone).
[x] Window DP optimal reorder (size 11): v6 — small/noise gain locally, CANDIDATE pending official-25 test.
C. Feasibility / budget
[ ] Better phase 1: constrained Smith's rule (order by O/pin with precedence chains merged, respecting intervals).
[ ] Tune PENALTY_W; try an adaptive penalty (increase while infeasible, decrease while feasible).
[ ] Detect when the budget is slack (Cost/B stays low) and drop the cost term emphasis, or vice versa.
D. Structure exploitation
[ ] Greedy-construct start: high-S, low-R next-hop selection with feasibility lookahead, replacing EDF-only start.
[ ] Beam search over positions (state = placed set impossible for N=500; use as local refinement on windows of ~10-12 with DP).
[ ] Window DP: optimal reorder of a small window (size 8-10) under precedence/interval/budget constraints.
[x] Precompute for each agent the top-K best successors/predecessors by (S - lambda*R) (v12/v17/v18 keepers; v19 adds DAG+interval feasibility filtering).
E. Engineering
[x] Faster RNG / avoid exp in hot loop / O(1) incremental deltas & zero-copy validation (v20: O(1) boundary S/R + prefO/prefPin deltas, early-exit validation, -25 exp guard).
[x] Throughput bundle v21: splitmix64 + Lemire multiply-shift bounded draws (no division) + interleaved float S/R pairs; 1.45-1.55x iterations, but CF +0.36 = tie: throughput saturated. Stop optimizing speed; only search quality now.
[ ] Cache-friendly matrix layout (float instead of double, or S and R interleaved) — measure first.
[ ] Keep -DDEBUG stats and a scripts/run_all.sh that outputs a markdown table.
Rejected / dead ends

(Move items here with a one-line reason and the version that tested them.)
