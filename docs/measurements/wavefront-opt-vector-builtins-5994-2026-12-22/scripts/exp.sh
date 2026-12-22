#!/bin/bash
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; D=/dev/shm/5994e; mkdir -p $D
for a in base head v2 clang; do cp l-$a $D/; chmod +x $D/l-$a; done
perf list 2>/dev/null | grep -i "stli\|stlf" | head -5
one() { local l=$1; shift; perf stat -x, -e cycles:u,instructions:u,branch-misses:u,ls_bad_status2.stli_other:u -o $D/st taskset -c 2 "$@" > $D/out 2> $D/err; local s=$?; echo "$l $s $(grep -E 'cycles|instr|branch|ls_bad' $D/st | cut -d, -f1 | tr '\n' ' ') $(cksum < $D/out | cut -d' ' -f1)"; }
for r in 1 2 3 4 5; do for k in 0 1 2 3; do for a in base head v2 clang; do one k$k-$a $D/l-$a $k 4000; done; done; done
rm -r $D
