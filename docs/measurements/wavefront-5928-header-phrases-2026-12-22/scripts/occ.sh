#!/usr/bin/env bash
# benchpress side: occ.sh BIN CORPUS N: mispredicted branches of one function of the shipped driver by address (precise IBS ops), cold runs.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh; [ -x proto/ibsread ] || "$CLANG" -O2 -o proto/ibsread proto/src/ibsread.c || exit 1; mkdir -p out/iw
for t in $1; do for c in $2; do o="$D/out/iw/${t}_$c"; bin="$D/bin-$t/buster-wf-cc"; args_for "$c" "$T/iw_$c.o"
  (cd "$RUNDIR"; taskset -c 2 perf record -q -R -m 4096 -e ibs_op/cnt_ctl=1,swfilt=1/u -c 190111 -o "$T/iw.data" -- bash -c 'n=$1; shift; for ((i=0;i<n;i++)); do "$@" >/dev/null 2>&1; done' _ "$3" "$bin" "${ARGS[@]}") >/dev/null 2>&1
  rm -f "$o.miss"; MISSRAW="$o.miss" proto/ibsread "$T/iw.data" buster-wf-cc abs > "$o.txt" 2>/dev/null; rm -f "$T"/iw.data "$T"/iw_*; nm -n "$bin" | grep -i " t " > "$o.nm"; wc -l "$o.miss" "$o.txt" | head -2 | tr '\n' ' '; echo; done; done
