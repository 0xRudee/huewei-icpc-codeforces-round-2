
Agent workflow

You are improving a heuristic solver. Work in short, measured iterations. Never guess whether a change helped: measure it.

0. Setup (once)
g++ -O2 -std=c++17 files/local_scorer.cpp -o local_scorer
Put contest instances in tests/ as tests/NN.in.
Create scripts/run_all.sh (see below) and make sure it prints one line per test: test, valid, points, ms.
Run the current best version and record the baseline in docs/EXPERIMENTS.md.
1. The loop (repeat)
Diagnose — pick the weakest lever using the per-term breakdown ((Q+G)/U, Cost/B, E) per test family. Write the hypothesis in one sentence.
Plan — choose ONE change from docs/IDEAS.md (or add a new idea first).
Implement — copy best version to solutions/solution_v{N+1}.cpp; edit only the copy.
Verify — compile with warnings (-Wall -Wextra), run all tests, check every output is valid.
Measure — compare against the best version on identical tests. Report mean, total, count of improved / worse tests, and the three worst regressions.
Decide — keep if total improves and nothing became invalid or slower than 4.5 s; otherwise revert (the file stays, marked rejected in the log).
Log — append a row and 3-5 lines of notes to docs/EXPERIMENTS.md. Update docs/IDEAS.md.
2. Debug mode (add to your solution behind an env var or compile flag -DDEBUG)

At exit print to stderr: iterations, accepted moves, final G, E, Cost/B, (Q+G)/U, best score reached and the time it was reached. Never print debug output in the submitted build.

3. scripts/run_all.sh (template)
bash
#!/usr/bin/env bash
# usage: scripts/run_all.sh solutions/solution_v2.cpp
set -e
SRC=$1; BIN=/tmp/$(basename "$SRC" .cpp)
g++ -O2 -std=c++17 -Wall -Wextra "$SRC" -o "$BIN"
mkdir -p out
for f in tests/*.in; do
  t=$(basename "$f" .in)
  s=$(date +%s%N)
  "$BIN" < "$f" > "out/$t.out"
  ms=$(( ($(date +%s%N) - s) / 1000000 ))
  res=$(./local_scorer "$f" "out/$t.out" 2>&1 | tail -n1)
  echo "$t | ${ms}ms | $res"
done

(Adapt the parsing to the scorer's real output format.)

4. Tuning rules
Tune constants with a small grid on a subset of ~8 tests covering different N and families, then confirm on all tests. Do not tune on one test.
Measure noise: run the same version with 3 seeds; ignore differences smaller than the spread.
Use wall-clock checks sparingly (every ~128-256 iterations).
5. Safety checklist before handing a version to the human
[ ] compiles clean with -O2 -std=c++17 -Wall -Wextra
[ ] all local tests valid
[ ] max runtime <= 4.5 s (internal limit <= 4.2 s)
[ ] N = 1 and tiny-N edge cases run
[ ] debug output disabled
[ ] logged in docs/EXPERIMENTS.md
