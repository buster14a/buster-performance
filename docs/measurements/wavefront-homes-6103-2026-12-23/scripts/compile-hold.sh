#!/bin/bash
# hold.sh ARMS REPS PAD CORPUS...: compile times, one process a unit, every run after itself, three fresh copies of each driver. ARMS: label:build,...
. "$HOME/buster-fast-bench/spmd-s1/corp.sh"; H=$(cd "$(dirname "$0")" && pwd); cd "$H" || exit 1; AR=${1//,/ }; R=$2; n=$3; shift 3; mkdir -p raw; T=/dev/shm/homes6103f; mkdir -p $T/lua
for c in "$@"; do L=(); O2=-O2; case $c in *0) O2=-O0;; esac
  for a in $AR; do args_for ${c%0} $T/${a%:*}.o; ARGS=("${ARGS[@]/#-O2/$O2}"); RUNDIR=${RUNDIR/spmd-s1/homes6103f}; L+=("${a%:*}" "$H/bin/cc-${a#*:}-$n" "${ARGS[@]}" :::); done; unset 'L[-1]'
  (cd $RUNDIR && "$H/wf_bench" --cpu 2 --reps $R --copies 3 --copy-dir $T --raw "$H/raw/$c-$n.raw" --pair -- "${L[@]}" > "$H/raw/$c-$n.txt" 2>&1; echo "$c $n exit $?" >> "$H/raw/done.txt")
done; rm -r $T
