#!/usr/bin/env bash
# usage: scripts/run_all.sh solutions/solution_vN.cpp
# Compiles, runs every tests/*.in, validates with ./local_scorer, writes out/results_<version>.csv
set -u
SRC="$1"; VER=$(basename "$SRC" .cpp); BIN="/tmp/$VER"
g++ -O2 -std=c++17 -Wall -Wextra "$SRC" -o "$BIN" || { echo "COMPILE FAILED"; exit 1; }
mkdir -p out
CSV="out/results_${VER}.csv"
echo "test,valid,points,ms" > "$CSV"
for f in tests/*.in; do
  t=$(basename "$f" .in)
  s=$(date +%s%N)
  timeout 10 "$BIN" < "$f" > "out/$t.$VER.out"; rc=$?
  ms=$(( ($(date +%s%N) - s) / 1000000 ))
  res=$(./local_scorer "$f" "out/$t.$VER.out" 2>&1 | tr '\n' ' ')
  # Parse: valid + points. ADAPT this block to the scorer's real output format.
  read valid pts < <(python3 - "$rc" "$res" <<'PY'
import re, sys
rc, res = int(sys.argv[1]), sys.argv[2]
m = re.search(r'points\s*[:=]?\s*([0-9].?[0-9]+)', res, re.I)
if not m:
    nums = re.findall(r'[0-9].?[0-9]+', res)
    pts = nums[-1] if nums else "0"
else:
    pts = m.group(1)
bad = rc != 0 or re.search(r'invalid|wrong|error|fail', res, re.I)
print(0 if bad else 1, pts if not bad else 0)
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
