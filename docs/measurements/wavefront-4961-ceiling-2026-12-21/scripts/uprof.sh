#!/usr/bin/env bash
# benchpress side: uprof.sh BIN RUNS CORPUS...: user cycles, instructions and mispredicts of cold processes by function.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; b="$1"; n="$2"; shift 2
. scripts/corp.sh
for c in "$@"; do
  args_for "$c" "$T/u_$c.o"
  for e in cycles:u:100003 instructions:u:200003 branch-misses:u:1009; do
    ev=${e%:*}; per=${e##*:}
    (cd "$RUNDIR"; taskset -c 2 perf record -q -e "$ev" -c "$per" -o "$T/u.data" -- bash -c 'n=$1; shift; for ((i=0;i<n;i++)); do "$@" >/dev/null 2>&1; done' _ "$n" "$b" "${ARGS[@]}") >/dev/null 2>&1
    echo "== $c $ev $per $n"
    perf report -i "$T/u.data" --comm "$(basename "$b" | cut -c1-15)" --stdio -F sample,symbol 2>/dev/null | grep -E "^ +[0-9]" | head -120
  done
  rm -f "$T/u.data" "$T/u_$c.o"
done
