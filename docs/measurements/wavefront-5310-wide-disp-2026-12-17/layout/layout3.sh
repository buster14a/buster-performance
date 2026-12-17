#!/usr/bin/env bash
# #5310 follow-up, part 3: main with a 331-byte filler at the start of .text.unlikely ("basefill") puts
# wf_engine_reset_warm and the rest of the cold section where head has them. Same code as main, head's layout.
set -u
D=/home/david/buster-fast-bench/5328-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5328-bench6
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
pair fill_a 9 base-p1040 basefill-p1040 head-p1040 base-p0 basefill-p64 head-p0
pair fill_b 9 base-p2112 basefill-p2112 head-p2112
EV=cycles:u,instructions:u,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,ex_ret_brn_misp:u
for b in base-p1040 basefill-p1040 head-p1040 basefill-p64 basefill-p2112 head-p2112 base-p2112; do
    (cd $W && $X timeout -k 5 120 taskset -c 2 perf stat -x, -r 5 -e $EV $D/sweep/$b "${MF[@]}") > $D/logs/layout/perf3_$b.txt 2>&1
    echo "PERF $b exit $?"
done
for b in basefill-p1040 head-p704; do
    (cd $W && $X timeout -k 5 120 taskset -c 2 perf record -q -e cycles:u -c 20000 -o $W/$b.data -- $D/sweep/$b "${MF[@]}") > $D/logs/layout/record_$b.log 2>&1
    echo "RECORD $b exit $?"
    perf report -i $W/$b.data --no-children --sort sym --stdio -q 2>/dev/null | head -40 > $D/logs/layout/report_$b.txt
done
rm -rf $W
echo ALL-DONE
