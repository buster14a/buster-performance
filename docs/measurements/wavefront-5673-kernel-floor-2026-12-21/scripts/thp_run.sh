#!/usr/bin/env bash
# Whole-core cycles a compile with the compiler's text and read-only data as 4 KiB pages of the page cache and as one
# 2 MiB page of it: two copies of the same file, one collapsed by thpfile (run under the lock; buster#5673).
# usage: thp_run.sh CORPUS RUNS
set -uo pipefail
W=$HOME/buster-fast-bench/5673-claude
C=$1; N=$2
OUT=/dev/shm/5673/$C; mkdir -p "$OUT"; . "$W/corp.sh"; args_for "$C"; cd "$RUNDIR"
RES=$W/res/thp; mkdir -p "$RES"
SP=$W/bin/spawnn2
EV=cycles:u,cycles:k,instructions:u,instructions:k,page-faults
[ -f "$W/bin/wf-cc-4k" ] || cp "$W/bin/buster-wf-cc-thp" "$W/bin/wf-cc-4k"
[ -f "$W/bin/wf-cc-2m" ] || cp "$W/bin/buster-wf-cc-thp" "$W/bin/wf-cc-2m"
cat "$W/bin/wf-cc-4k" "$W/bin/wf-cc-2m" > /dev/null
"$W/bin/thpfile" "$W/bin/wf-cc-2m" > "$RES/${C}_collapse.txt" 2>&1; echo "thpfile rc=$?" >> "$RES/${C}_collapse.txt"
for b in buster-wf-cc wf-cc-4k wf-cc-2m; do "$W/bin/$b" "${ARGS[@]}" || exit 1; sha256sum "$OUT/o.o" 2>/dev/null | cut -c1-16 >> "$RES/${C}_objects.txt"; done
for round in 1 2 3; do
  for b in buster-wf-cc wf-cc-4k wf-cc-2m; do
    perf stat -a -C 2 -x, -r 3 -e "$EV" -o "$RES/${C}_${b}_$round.csv" -- taskset -c 2 "$SP" "$N" "$W/bin/$b" "${ARGS[@]}" || exit 1
  done
done
# where the 2 MiB copy's text is mapped from, while it runs
strace -f -o /dev/null -e trace=exit_group -e inject=exit_group:delay_enter=1500000 "$W/bin/wf-cc-2m" "${ARGS[@]}" &
sleep 0.7
pid=$(pgrep -x wf-cc-2m | head -1)
grep -E "^[0-9a-f]+-[0-9a-f]+ |^Rss|FilePmdMapped|AnonHugePages" "/proc/$pid/smaps" | head -24 > "$RES/${C}_smaps_2m.txt"
wait
echo "runs $N" > "$RES/${C}_runs.txt"
grep -h FilePmd "$RES/${C}_collapse.txt"; grep -c . "$RES/${C}_objects.txt"
