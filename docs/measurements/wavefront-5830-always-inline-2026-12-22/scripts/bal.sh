#!/bin/bash
# bal.sh CORPUS REPS PAD...: arms main, head, head, main, three fresh copies each, order balanced
D="$HOME/buster-fast-bench/5830-claude-2"; cd "$D"; . ./corp.sh; c=$1; R=$2; shift 2; mkdir -p raw7
for n in "$@"; do L=(); for a in m1:gm h1:gh h2:gh m2:gm; do args_for $c $T/${a%:*}.o; L+=("${a%:*}" "$D/${a#*:}-$n" "${ARGS[@]}" :::); done; unset 'L[-1]'
 (cd $RUNDIR; "$D/wf_bench" --cpu 2 --reps $R --copies 3 --copy-dir $T --raw "$D/raw7/$c-$n.raw" --pair -- "${L[@]}" > /dev/null 2>&1; echo "$c $n $?"); done
for a in gm gh; do args_for $c $T/m.o; (cd $RUNDIR; echo "$c counters $a $(taskset -c 2 perf stat -r 8 -x, -e instructions:u,cycles:u,branch-misses:u "$D/$a-$1" "${ARGS[@]}" 2>&1 >/dev/null | awk -F, '{printf "%s %s ",$3,$1}')"); done; rm -rf $T
