#!/usr/bin/env bash
# #5301: isolation on the musl batch: main m8, head p10, p10 without the flat-evaluator change (noflat), and p10
# without the __has_include, guard-skip and dep_sys hooks (nohooks). perf stat -r 20, two placements, one grant each.
set -u
D=/home/david/buster-fast-bench/5301-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5301-r11
export EXCLUSIVE_OWNER=claude-5301 EXCLUSIVE_TITLE="Wavefront #5301: main vs head timing" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5301
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W && cd $W
mapfile -t MUSL < $B/musl1336.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
for p in 0 1040; do for arm in m8 p10 noflat nohooks; do
    $X timeout -k 5 300 taskset -c 2 perf stat -x, -r 20 -e instructions:u,cycles:u,branch-misses:u $D/$arm/buster-wf-cc-p$p "${MF[@]}" -c "${MUSL[@]}" > /dev/null 2> $D/logs/pstat11_musl_${arm}_p$p.txt
    echo "PSTAT $arm p$p"
done; done
rm -rf $W
echo ALL-DONE
