#!/usr/bin/env bash
# #5310 / PR #5333: musl batch re-run (placement check) and user-space counters per arm and placement.
set -u
D=/home/david/buster-fast-bench/5328-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5328-bench2
export EXCLUSIVE_OWNER=claude-5310 EXCLUSIVE_TITLE="Wavefront #5310: musl re-check" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5333
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W
mapfile -t MUSL < $B/musl1336.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c "${MUSL[@]}")
A=(); sep=0
for p in 64 1040 2112; do for arm in base head; do [ $sep -eq 1 ] && A+=(":::"); sep=1; A+=("$arm-p$p" "$D/$arm/buster-wf-cc-p$p" "${MF[@]}"); done; done
(cd $W && $X $D/wf_bench --reps 11 --raw $D/logs/musl1336_r2.raw --pair -- "${A[@]}") > $D/logs/musl1336_r2.txt 2>&1
echo "RUN musl r2 exit $?"
for p in 64 1040 2112; do for arm in base head; do
  (cd $W && $X taskset -c 2 perf stat -x, -r 5 -e cycles:u,instructions:u,branch-misses:u $D/$arm/buster-wf-cc-p$p "${MF[@]}") > $D/logs/musl_perf_${arm}_p$p.txt 2>&1
  echo "PERF $arm p$p exit $?"
done; done
rm -rf $W
echo ALL-DONE
