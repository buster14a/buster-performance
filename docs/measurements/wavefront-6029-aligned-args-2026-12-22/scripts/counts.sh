#!/usr/bin/env bash
# Exact user instructions and mispredicts of base and head at placement 0, and whether the objects are the same.
. ~/buster-fast-bench/6029-claude/scripts/env.sh; cd "$D"
for c in sqlite shell radbin lnk lua musl raddbg; do for a in base head; do
  args_for $c $T/$a.o; cd "$RUNDIR"; taskset -c 2 "$D/bin/$a-cc-p0" "${ARGS[@]}" || echo "FAIL $c $a"
  if [ "$RUNDIR" = "$T" ]; then s=$(sha256sum < $T/$a.o); else s=$(cat "$RUNDIR"/*.o | sha256sum); fi
  taskset -c 2 perf stat -r 15 -x, -e instructions:u,branch-misses:u,cycles:u -o $T/st "$D/bin/$a-cc-p0" "${ARGS[@]}"
  echo "$c $a $(grep -v '^#' $T/st | cut -d, -f1 | tr '\n' ' ') ${s:0:16}"; cd "$D"; done; done > out/counts.txt
cat out/counts.txt
