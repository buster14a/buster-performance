#!/usr/bin/env bash
# #5301 / PR #5336: whole-process counters of buster-wf-cc on the musl 1,336-unit batch, main (e1a78d29) vs head
# (ac4317cf), two placements each, one grant per run.
set -u
D=/home/david/buster-fast-bench/5301-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5301-pstat5
export EXCLUSIVE_OWNER=claude-5301 EXCLUSIVE_TITLE="Wavefront #5301: main vs head timing" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5336
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W && cd $W
mapfile -t MUSL < $B/musl1336.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
for p in 0; do for arm in main pr noreplay nostart; do
    $X timeout -k 5 300 taskset -c 2 perf stat -x, -r 20 -e instructions:u,cycles:u,instructions:k,cycles:k,page-faults,branch-misses:u $D/$arm/buster-wf-cc-p$p "${MF[@]}" -c "${MUSL[@]}" > /dev/null 2> $D/logs/pstat5_musl_${arm}_p$p.txt
    echo "PSTAT $arm p$p exit $?"
done; done
rm -rf $W
echo ALL-DONE
