#!/usr/bin/env bash
# ab.sh CORPUS ROUNDS REPS TAG ARM...: interleaved cold compiles of the arms on CPU 2 under perf stat. An arm mNN is the
# experiment's driver run by the name cc-mNN (links to one file: every mode shares its pages); any other arm is its own driver
# cc-ARM. Every round copies the drivers afresh to tmpfs, so a round is one placement of each driver's pages, and rotates
# the arm order; an arm runs once uncounted before its counted REPS. One lock hold. Appends
# "round arm cycles:u cycles:k instructions:u l2-read-misses:u" to res/CORPUS.TAG.ab.txt; every run's exit status is checked and
# every arm's object is compared with the first arm's.
set -euo pipefail
DIR=~/buster-fast-bench/5704-claude
OUT=/dev/shm/5704-claude; rm -rf "$OUT"; mkdir -p "$OUT/bin" "$DIR/res"
CORPUS="$1"; ROUNDS="$2"; REPS="$3"; TAG="$4"; shift 4
source "$DIR/corp.sh"; args_for "$CORPUS"
ARMS=("$@"); N=${#ARMS[@]}
R="$DIR/res/$CORPUS.$TAG.ab.txt"; L="$DIR/res/$CORPUS.$TAG.ab.log"
: > "$R"; { date -u +%FT%TZ; cat /proc/loadavg; } > "$L"
place() {
  rm -rf "$OUT/bin"; mkdir "$OUT/bin"
  for a in "${ARMS[@]}"; do
    case "$a" in
    m??) [ -e "$OUT/bin/cc-exp" ] || cp "$DIR/cc-exp" "$OUT/bin/cc-exp"; ln -s cc-exp "$OUT/bin/cc-$a" ;;
    *) cp "$DIR/cc-$a" "$OUT/bin/cc-$a" ;;
    esac
  done
}
run() { env -i setarch -R taskset -c 2 "$OUT/bin/cc-$1" "${ARGS[@]}"; }
place
for a in "${ARMS[@]}"; do
  run "$a" || { echo "arm $a failed" | tee -a "$L"; exit 1; }
  echo "$a $(sha256sum < "$OUT/o.o" | cut -c1-16) $(stat -c %s "$OUT/o.o")" >> "$L"
done
[ "$(cut -d' ' -f2,3 "$L" | tail -n "$N" | sort -u | wc -l)" = 1 ] || { echo "objects differ" | tee -a "$L"; exit 1; }
for r in $(seq 1 "$ROUNDS"); do
  place
  for j in $(seq 0 $((N - 1))); do
    a=${ARMS[$(((j + r) % N))]}
    run "$a" || { echo "arm $a failed in round $r" | tee -a "$L"; exit 1; }
    perf stat -x, -r "$REPS" -e "${EVENTS:-cycles:u,cycles:k,instructions:u,l2_cache_req_stat.ls_rd_blk_c:u}" -o "$OUT/st" -- env -i setarch -R taskset -c 2 "$OUT/bin/cc-$a" "${ARGS[@]}" || { echo "arm $a failed under perf in round $r" | tee -a "$L"; exit 1; }
    echo "$r $a $(grep -v '^#' "$OUT/st" | grep . | cut -d, -f1 | tr '\n' ' ')" >> "$R"
    grep -v '^#' "$OUT/st" | grep . | cut -d, -f5 | sort -u | tr '\n' ' ' >> "$L"
  done
done
{ echo; cat /proc/loadavg; } >> "$L"
python3 "$DIR/ab_summary2.py" "$R" "${ARMS[0]}" | tee -a "$L"
rm -rf "$OUT"
