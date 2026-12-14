#!/bin/bash
# usage: stage2.sh MARCH OUTDIR
set -euo pipefail
S=/tmp/claude-0/s/898559805498/scratchpad
march=$1; out=$2; mkdir -p $out
mapfile -d "" -t srcs < $S/sources.argv
mapfile -d "" -t flags < <(tr "\\0" "\\n" < $S/flags.argv | grep -vxE -- "-O3|-Wall|-Werror" | sed "s/^-march=native$/-march=$march/" | tr "\\n" "\\0")
objs=()
i=0
for s in "${srcs[@]}"; do o=$out/unit-$i.o; ./build/compiler --lanes 1 "${flags[@]}" -c -o $o $s; objs+=($o); i=$((i+1)); done
clang -no-pie "${objs[@]}" -lm -ldl -lpthread -o $out/compiler
