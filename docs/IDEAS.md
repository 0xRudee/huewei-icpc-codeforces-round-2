
Improvement backlog (highest expected value first)

Status: [ ] todo [~] in progress [x] done [-] rejected

A. Measurement (do first)
[ ] Per-test breakdown: print (Q+G)/U, Cost/B, E and which family each test belongs to.
[ ] Noise measurement: 3 seeds per version.
[ ] Time-to-best curve: when does the best solution appear? (decides restarts vs longer annealing)
B. Search quality
[ ] Calibrate and tune TEMP_START_F, TEMP_END_F (try 0.2/0.005, 0.5/0.01, 1.0/0.02).
[ ] Reheating / restarts from the best solution once the temperature has bottomed out.
[ ] Or-opt of chains that respect precedence (move a whole DAG chain as one unit).
[ ] Or-2opt / 3-opt segment variants for the directed S/R matrices (no free reversal: both S and R are asymmetric).
[ ] Lin-Kernighan style ejection chains for the path-TSP part (G and E).
[ ] Adaptive move probabilities (reward moves that produce accepted improvements).
[ ] Final deterministic hill-climb (best-improvement over adjacent swaps + inserts) from the best state.
C. Feasibility / budget
[ ] Better phase 1: constrained Smith's rule (order by O/pin with precedence chains merged, respecting intervals).
[ ] Tune PENALTY_W; try an adaptive penalty (increase while infeasible, decrease while feasible).
[ ] Detect when the budget is slack (Cost/B stays low) and drop the cost term emphasis, or vice versa.
D. Structure exploitation
[ ] Greedy-construct start: high-S, low-R next-hop selection with feasibility lookahead, replacing EDF-only start.
[ ] Beam search over positions (state = placed set impossible for N=500; use as local refinement on windows of ~10-12 with DP).
[ ] Window DP: optimal reorder of a small window (size 8-10) under precedence/interval/budget constraints.
[ ] Precompute for each agent the top-K best successors by (S - lambda*R) to focus move proposals.
E. Engineering
[ ] Faster RNG / avoid exp in hot loop (precompute threshold: accept iff delta > temp * log(u)).
[ ] Cache-friendly matrix layout (float instead of double, or S and R interleaved) — measure first.
[ ] Keep -DDEBUG stats and a scripts/run_all.sh that outputs a markdown table.
Rejected / dead ends

(Move items here with a one-line reason and the version that tested them.)
