#!/usr/bin/env bash
# benchpress side: ibscold.sh TREE CORPUS RUNS PERIOD: IBS samples of cold runs of bin-TREE/buster-wf-ccg by address, with source lines, into out/ibs/TREE_CORPUS.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; t="$1"; c="$2"; n="$3"; per="$4"
. scripts/corp.sh
[ proto/ibsread -nt proto/src/ibsread.c ] || "$CLANG" -O2 -o proto/ibsread proto/src/ibsread.c || exit 1
mkdir -p out/ibs; o="$D/out/ibs/${t}_$c${TAG:-}"; bin="$D/bin-$t/buster-wf-ccg"
args_for "$c" "$T/ic_$c.o"
(cd "$RUNDIR"; "$bin" "${ARGS[@]}" >/dev/null 2>&1 || echo "$c exit $?"
 taskset -c 2 perf record -q -R -m 4096 -e ibs_op/cnt_ctl=1,swfilt=1/u -c "$per" -o "$T/ic.data" -- bash -c 'n=$1; shift; for ((i=0;i<n;i++)); do "$@" >/dev/null 2>&1; done' _ "$n" "$bin" "${ARGS[@]}") >/dev/null 2>&1
ls -la "$T/ic.data" | awk '{print $5}'
rm -f "$o.miss"; MISSRAW="$o.miss" proto/ibsread "$T/ic.data" buster-wf-ccg abs > "$o.txt"
rm -f "$T"/ic.data "$T"/ic_*
awk '$5>0{print "0x"$1}' "$o.txt" | addr2line -i -f -a -e "$bin" > "$o.lines"
wc -l < "$o.txt"
