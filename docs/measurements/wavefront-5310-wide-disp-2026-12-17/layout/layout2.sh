#!/usr/bin/env bash
# #5310 follow-up, part 2: the six placements wf_bench's 8-arm cap left out, and where the cycles go at p1040.
set -u
D=/home/david/buster-fast-bench/5328-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5328-bench5
export EXCLUSIVE_OWNER=claude-5310 EXCLUSIVE_TITLE="Wavefront #5310: musl layout investigation" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5310
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W $D/logs/layout
mapfile -t MUSL < $B/musl1336.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c "${MUSL[@]}")
pair() {
    local name=$1 reps=$2; shift 2; local A=(); local sep=0
    for b in "$@"; do [ $sep -eq 1 ] && A+=(":::"); sep=1; A+=("$b" "$D/sweep/$b" "${MF[@]}"); done
    (cd $W && $X timeout -k 5 400 $D/wf_bench --reps $reps --raw $D/logs/layout/$name.raw --pair -- "${A[@]}") > $D/logs/layout/$name.txt 2>&1
    echo "PAIR $name exit $?"
}
pair sweep_c 7 base-p768 head-p768 base-p1040 head-p1040 base-p1280 head-p1280 base-p2560 head-p2560
pair sweep_d 7 base-p3072 head-p3072 base-p3584 head-p3584
for b in base-p1040 head-p1040 base-p1376 head-p704; do
    (cd $W && $X timeout -k 5 120 taskset -c 2 perf record -q -e cycles:u -c 20000 -o $W/$b.data -- bash -c 'for i in 1 2 3 4 5; do "$0" "$@" || exit 1; done' $D/sweep/$b "${MF[@]}") > $D/logs/layout/record_$b.log 2>&1
    echo "RECORD $b exit $?"
    perf report -i $W/$b.data --no-children --sort sym --stdio -q 2>/dev/null | head -40 > $D/logs/layout/report_$b.txt
done
rm -rf $W
echo ALL-DONE
