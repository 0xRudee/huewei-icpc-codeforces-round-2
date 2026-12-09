#!/usr/bin/env bash
# usage: scripts/run_all.sh solutions/solution_vN.cpp
# Compiles, runs every tests/*.in, validates with ./local_scorer, writes out/results_<version>.csv
set -u
SRC="$1"; VER=$(basename "$SRC" .cpp); BIN="/tmp/$VER"
g++ -O2 -std=c++17 -Wall -Wextra "$SRC" -o "$BIN" || { echo "COMPILE FAILED"; exit 1; }
if [[ ! -x ./local_scorer ]]; then
  if [[ -f files/local_scorer.cpp ]]; then
    g++ -O2 -std=c++17 files/local_scorer.cpp -o local_scorer || { echo "SCORER BUILD FAILED"; exit 1; }
  else
    echo "MISSING ./local_scorer (and files/local_scorer.cpp)"; exit 1
  fi
fi
mkdir -p out
CSV="out/results_${VER}.csv"
echo "test,valid,points,ms" > "$CSV"
for f in tests/*.in; do
  t=$(basename "$f" .in)
  s=$(date +%s%N)
  timeout 10 "$BIN" < "$f" > "out/$t.$VER.out"; rc=$?
  ms=$(( ($(date +%s%N) - s) / 1000000 ))
  res=$(./local_scorer "$f" "out/$t.$VER.out" 2>&1 | tr '\n' ' '); sc_rc=$?
  # Parse the official scorer format: "valid: yes|no" and "points: <value>".
  read valid pts < <(python3 - "$rc" "$sc_rc" "$res" <<'PY'
import re, sys
src_rc, sc_rc, res = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
vm = re.search(r'valid\s*:\s*(yes|no)', res, re.I)
pm = re.search(r'points\s*:\s*([-+0-9.eE]+)', res)
good = src_rc == 0 and sc_rc == 0 and bool(vm) and vm.group(1).lower() == "yes"
print(1 if good else 0, (pm.group(1) if good and pm else "0"))
PY
)
  echo "$t,$valid,$pts,$ms" >> "$CSV"
  printf "%s | %sms | valid=%s | points=%s\n" "$t" "$ms" "$valid" "$pts"
done
python3 - "$CSV" <<'PY'
import csv, sys
rows = list(csv.DictReader(open(sys.argv[1])))
pts = [float(r["points"]) for r in rows]
print(f"\nTESTS={len(rows)} MEAN={sum(pts)/max(1,len(pts)):.4f} TOTAL={sum(pts):.4f} "
      f"MAXMS={max(int(r['ms']) for r in rows) if rows else 0} "
      f"INVALID={sum(1 for r in rows if r['valid']=='0')}")
PY
