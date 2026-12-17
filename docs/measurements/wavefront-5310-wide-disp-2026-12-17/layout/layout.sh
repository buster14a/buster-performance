#!/usr/bin/env bash
# #5310 follow-up: is head-p1040's musl slowdown code placement? One lock grant per run.
set -u
D=/home/david/buster-fast-bench/5328-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5328-bench4
export EXCLUSIVE_OWNER=claude-5310 EXCLUSIVE_TITLE="Wavefront #5310: musl layout investigation" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5310
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W $D/logs/layout
mapfile -t MUSL < $B/musl1336.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c "${MUSL[@]}")
pair() { # name reps bins...
    local name=$1 reps=$2; shift 2; local A=(); local sep=0
    for b in "$@"; do [ $sep -eq 1 ] && A+=(":::"); sep=1; A+=("$b" "$D/sweep/$b" "${MF[@]}"); done
    (cd $W && $X timeout -k 5 400 $D/wf_bench --reps $reps --raw $D/logs/layout/$name.raw --pair -- "${A[@]}") > $D/logs/layout/$name.txt 2>&1
    echo "PAIR $name exit $?"
}
# 1. Same front-end layout test: base-p1376 lays its warm front end out as head-p1040 does.
pair targeted 11 base-p1040 base-p1376 head-p704 head-p1040
# 2. Front-end counters for the same four.
EV=cycles:u,instructions:u,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,ex_ret_brn_misp:u
for b in base-p1040 base-p1376 head-p704 head-p1040; do
    (cd $W && $X timeout -k 5 120 taskset -c 2 perf stat -x, -r 5 -e $EV $D/sweep/$b "${MF[@]}") > $D/logs/layout/perf_$b.txt 2>&1
    echo "PERF $b exit $?"
done
# 3. Placement sweep, 14 placements per build, split in two runs to keep each grant short.
pair sweep_a 7 base-p0 head-p0 base-p256 head-p256 base-p512 head-p512 base-p704 head-p704 base-p768 head-p768 base-p1040 head-p1040 base-p1280 head-p1280
pair sweep_b 7 base-p1376 head-p1376 base-p1536 head-p1536 base-p1792 head-p1792 base-p2112 head-p2112 base-p2560 head-p2560 base-p3072 head-p3072 base-p3584 head-p3584
rm -rf $W
echo ALL-DONE
