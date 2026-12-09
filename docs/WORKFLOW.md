
Agent workflow

You are improving a heuristic solver. Work in short, measured iterations. Never guess whether a change helped: measure it.

EVALUATION POLICY (replaces any conflicting text in this file; set by the human 2026-12-09)
The only scores that exist are Codeforces submission results. The human submits and pastes
per-test results into docs/results/<version>_cf.txt.
Local tools are for correctness ONLY: validity (permutation, precedence, position
intervals, budget; statement-exact checker), runtime/memory (internal 4.2s, hard 5s,
256MB), sample regressions (sample1 -> ~14.07149, sample2 -> ~0.18363), and edge cases
(N=1, tiny N, very tight budget, dense precedence, narrow intervals).
- Never use a local score to rank, tune, accept or reject heuristics. Do not build
  synthetic suites to get a "signal"; without the real instances there is none.
- Record in docs/EXPERIMENTS.md ONLY: [CF] per-test points pasted by the human, and
  [LOCAL] validity / runtime / sample-check outcomes. Local scores are not results.
- Never invent or back-fill [CF] numbers. Missing number = "not measured".
- Work by candidate: one change, validate + time locally, write hypothesis / families
  helped-or-hurt / risk in EXPERIMENTS.md, hand the human ONE candidate, wait for [CF]
  before building on it. Keep CF submission count in mind.
- Keeper = best [CF] total with no invalid tests. v2 stays keeper until a [CF] beats it.
- Choose what to build by problem-structure reasoning and pasted [CF] per-test results.
- If the next step needs real scores, STOP and ask the human to submit.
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
Measure — ONLY [CF] results decide quality: compare mean, total, improved/worse counts,
three worst regressions against the keeper. Local runs only ever check validity/runtime/samples.
Decide — a challenger replaces the keeper only if its [CF] total beats the keeper's with no
invalid tests and max runtime <= 4.5s; otherwise the keeper stands (file stays, logged unproven/rejected).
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
No tuning by local score (see evaluation policy). Constants change only as a stated
candidate hypothesis, submitted to Codeforces; differences smaller than [CF]-observed
run-to-run spread count as zero.
Use wall-clock checks sparingly (every ~128-256 iterations).
5. Safety checklist before handing a version to the human
[ ] compiles clean with -O2 -std=c++17 -Wall -Wextra
[ ] all local tests valid
[ ] max runtime <= 4.5 s (internal limit <= 4.2 s)
[ ] N = 1 and tiny-N edge cases run
[ ] debug output disabled
[ ] logged in docs/EXPERIMENTS.md
