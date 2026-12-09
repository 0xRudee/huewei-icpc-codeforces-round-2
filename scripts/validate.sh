#!/usr/bin/env bash
# usage: scripts/validate.sh solutions/solution_vN.cpp [extra instances...]
# Official-scorer validation gate (NOT a ranking tool): builds the candidate and runs it
# on the statement samples, the edge-case set, and any extra instances. Every output is
# checked by ./local_scorer (the official scorer). Fails (exit 1) on any invalid output,
# on sample-score mismatch, or on runtime > 4500 ms.
set -u
SRC="$1"; shift || true
VER=$(basename "$SRC" .cpp); BIN="/tmp/$VER"
g++ -O2 -std=c++17 -Wall -Wextra "$SRC" -o "$BIN" || { echo "COMPILE FAILED"; exit 1; }
if [[ ! -x ./local_scorer ]]; then
  g++ -O2 -std=c++17 files/local_scorer.cpp -o local_scorer || { echo "SCORER BUILD FAILED"; exit 1; }
fi
mkdir -p out
files=(tests/sample1.in tests/sample2.in tests/edge/*.in)
[[ $# -gt 0 ]] && files+=("$@")

fail=0
for f in "${files[@]}"; do
  [[ -f "$f" ]] || continue
  t=$(basename "$f" .in)
  s=$(date +%s%N)
  timeout 6 "$BIN" < "$f" > "out/$t.$VER.out"; rc=$?
  ms=$(( ($(date +%s%N) - s) / 1000000 ))
  res=$(./local_scorer "$f" "out/$t.$VER.out" 2>&1 | tr '\n' ' '); sc=$?
  read -r valid pts < <(python3 - "$rc" "$sc" "$res" <<'PY'
import re, sys
src_rc, sc_rc, res = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
vm = re.search(r'valid\s*:\s*(yes|no)', res, re.I)
pm = re.search(r'points\s*:\s*([-+0-9.eE]+)', res)
good = src_rc == 0 and sc_rc == 0 and bool(vm) and vm.group(1).lower() == "yes"
print(1 if good else 0, (pm.group(1) if good and pm else "0"))
PY
)
  note=""
  if [[ "$t" == "sample1" ]]; then
    note=$(python3 -c "print('SAMPLE-OK' if abs($pts-14.0714859355)<1e-6 else 'SAMPLE-MISMATCH')")
  elif [[ "$t" == "sample2" ]]; then
    note=$(python3 -c "print('SAMPLE-OK' if abs($pts-0.1836316438)<1e-6 else 'SAMPLE-MISMATCH')")
  fi
  [[ "$valid" == "1" ]] || fail=1
  [[ "$ms" -le 4500 ]] || fail=1
  [[ "$note" == *MISMATCH* ]] && fail=1
  printf "%-18s %5sms  valid=%s  points=%s  %s\n" "$t" "$ms" "$valid" "$pts" "$note"
done
echo
if [[ "$fail" == "0" ]]; then echo "VALIDATION: PASS ($VER)"; else echo "VALIDATION: FAIL ($VER)"; exit 1; fi
