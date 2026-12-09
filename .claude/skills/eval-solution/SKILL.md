---
name: eval-solution
description: Compile a Problem A solver version, run it on every local test, validate with local_scorer, and produce a comparison table against the current best version. Use whenever a solution file was created or modified and its quality needs to be measured.
---

# eval-solution

When to use

After creating or editing any solutions/solution_vN.cpp, and before claiming an improvement.

Steps
Compile: g++ -O2 -std=c++17 -Wall -Wextra solutions/solution_vN.cpp -o /tmp/vN. Fix every warning that could affect behavior.
Run scripts/run_all.sh solutions/solution_vN.cpp (create it from docs/WORKFLOW.md if missing).
Parse the results into {test, valid, points, ms}.
Run the same for the best version so far (or reuse its saved results in out/).
Output a table with: mean, total, max ms, number of invalid tests, number of tests improved / worse, and the three worst per-test regressions with their deltas.
If any test is invalid or max ms > 4500, state it first and stop recommending the version.
Append a row to docs/EXPERIMENTS.md.
Output format

A short markdown table plus a one-line verdict: KEEP, REJECT, or NEEDS MORE DATA (differences below noise). Never report a score computed by your own code; use local_scorer output only.
