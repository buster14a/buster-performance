#!/bin/bash
# at.sh TAG CORPORA PADS ARM...: wf_bench over several arms
D="$HOME/buster-fast-bench/5830-claude-2"; cd "$D"; . ./corp.sh; t=$1; C=$2; P=$3; shift 3; mkdir -p $t
for c in $C; do for n in $P; do L=(); for a in "$@"; do args_for $c $T/$a.o; L+=("$a" "$D/$a-$n" "${ARGS[@]}" :::); done; unset 'L[-1]'
 (cd $RUNDIR; "$D/wf_bench" --cpu 2 --reps 13 --copies 4 --copy-dir $T --raw "$D/$t/$c-$n.raw" --pair -- "${L[@]}" >/dev/null 2>&1; echo "$c $n $?"); done; done; rm -rf $T
