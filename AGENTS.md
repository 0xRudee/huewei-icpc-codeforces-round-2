
Project: ICPC 2026 Online Challenge 2 — Problem A (Multi-Agent Collaboration Routing)

Optimization problem (Codeforces contest 2291, problem A). Output a permutation of N agents that maximizes a score while satisfying precedence, position-interval and token-budget constraints. Score is NOT normalized against a jury solution; every valid output earns points, invalid earns 0.

Read first (in this order)
docs/PROBLEM.md — condensed spec, score formula, input/output format, pitfalls
docs/WORKFLOW.md — the loop you must follow for every change
docs/EXPERIMENTS.md— history of versions and results (append, never rewrite)
docs/IDEAS.md — prioritized backlog of improvements
Layout
solutions/solution_vN.cpp one file per version, never edit an old version in place
files/local_scorer.cpp official scorer (from contest materials) -> build to ./local_scorer
tests/ instances (*.in) and generated outputs
scripts/ run_all.sh, compare.py (create if missing, see WORKFLOW.md)
Hard rules
Language: C++ (GNU G++23 on Codeforces). Single file, standard library only, no threads assumptions.
Limits: 5 s wall time, 256 MB. Internal time budget must stay <= 4.2 s (judge machine may be slower).
Never submit/keep a version that produced an invalid output on any local test.
Always validate with ./local_scorer INSTANCE OUTPUT; do not trust your own score formula alone.
Every change = new version file + a row in docs/EXPERIMENTS.md (even if it was worse).
Change one thing at a time unless the change is a bundled rewrite (then say so in the log).
Compare versions by per-test points on the SAME tests; report mean and total plus worst regressions.
Randomness: fixed seed in the committed version. Use several seeds only when measuring noise.
Definition of done for a version

Compiles with -O2 -std=c++17 (and -std=c++20 if available), all tests valid, max runtime <= 4.5 s locally, logged in EXPERIMENTS.md, and total points >= previous best (or an explicit note explaining why it is kept anyway).
