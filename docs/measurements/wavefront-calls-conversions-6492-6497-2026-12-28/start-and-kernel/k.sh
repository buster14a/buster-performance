#!/bin/bash
# k.sh SWEEPDIR DRIVER ROUNDS OUT [OPTIONS]: user and kernel counters of base and head in each placement, over the files of list.txt
cd "$(dirname "$0")"; T=${TAIL:-}; D=$1; B=$2; N=$3; O=$4; shift 4; W=/dev/shm/claude-6712-k; mkdir $W || exit 1; trap "rm -rf $W" EXIT
sed "s#@I@#$D/wavefront-inputs#g" list.txt > $W/list; A=(); for a in base head ${T:+tail}; do [ $a = tail ] && R=$T || R=$D/$a; for p in $(ls $R); do mkdir -p $W/$a-$p; cp $R/$p/$B $W/$a-$p/$B; A+=($a-$p); done; done
: > $O
for ((r = 0; r <= N; r++)); do for a in $(printf '%s\n' "${A[@]}" | shuf); do
  taskset -c 3 perf stat -x, -o $W/st -e cycles:u,cycles:k,instructions:u,instructions:k,page-faults ./runall $W/$a/$B $W/list $W/x.o "$@" 2>>$O.err || echo "fail $a" >> $O.err
  [ $r = 0 ] || awk -F, -v a=$a -v r=$r '$3 != "" {print a, r, $3, $1}' $W/st >> $O; done; done; echo ok > $O.done
