#!/usr/bin/env bash
# benchpress side: ibswait.sh "BINS" CORPUS RUNS PERIOD: waits of mispredicted branches in cold runs of shipped drivers, by function.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; c="$2"; n="$3"; per="$4"
. scripts/corp.sh
"$CLANG" -O2 -o proto/ibsread proto/src/ibsread.c || exit 1
mkdir -p out/iw
for t in $1; do
  o="$D/out/iw/${t}_$c"; bin="$D/bin-$t/buster-wf-cc"; args_for "$c" "$T/iw_$c.o"
  (cd "$RUNDIR"; taskset -c 2 perf record -q -R -m 4096 -e ibs_op/cnt_ctl=1,swfilt=1/u -c "$per" -o "$T/iw.data" -- bash -c 'n=$1; shift; for ((i=0;i<n;i++)); do "$@" >/dev/null 2>&1; done' _ "$n" "$bin" "${ARGS[@]}") >/dev/null 2>&1
  rm -f "$o.miss"; MISSRAW="$o.miss" proto/ibsread "$T/iw.data" buster-wf-cc abs > "$o.txt" 2>/dev/null; rm -f "$T"/iw.data "$T"/iw_*
  nm -n "$bin" | grep -i " t " > "$o.nm"
done
wc -l out/iw/*_$c.miss | tail -1
