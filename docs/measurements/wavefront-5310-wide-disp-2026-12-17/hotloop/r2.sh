#!/usr/bin/env bash
# #5310 follow-up: current main vs the hot-loop-neutral head, wf_bench --pair, 3 placements, one grant per run.
set -u
D=/home/david/buster-fast-bench/5328-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
RAD=/dev/shm/graft-4991/rad/raddebugger-tape-5b0d5f6
W=/dev/shm/5328-bench7
L=$D/logs/r2
export EXCLUSIVE_OWNER=claude-5310 EXCLUSIVE_TITLE="Wavefront #5310: main vs hot-loop-neutral head" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5310
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W $L
mapfile -t LUA < $B/lua33.list
mapfile -t MUSL < $B/musl1336.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
RF=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/raddbg/raddbg_main.c)
run() { # name reps cwd args... ("@O@" -> per-arm output)
    local name=$1 reps=$2 cwd=$3; shift 3; local A=(); local sep=0
    for p in 64 1040 2112; do for a in main2 head2; do
        [ $sep -eq 1 ] && A+=(":::"); sep=1
        local x=(); for v in "$@"; do x+=("${v//@O@/$W/${name}_${a}_$p.o}"); done
        A+=("$a-p$p" "$D/r2/$a-p$p" "${x[@]}")
    done; done
    (cd "$cwd" && $X timeout -k 5 400 $D/wf_bench --reps $reps --raw $L/$name.raw --pair -- "${A[@]}") > $L/$name.txt 2>&1
    echo "RUN $name exit $?"
}
run musl1336 11 $W "${MF[@]}" -c "${MUSL[@]}"
run sqlite3 15 $W -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o @O@
run raddbg_main 11 $RAD/raddebugger/build "${RF[@]}" -o @O@
run lua33 11 $W -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA[@]}"
EV=cycles:u,instructions:u,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,ex_ret_brn_misp:u
for p in 64 1040 2112; do for a in main2 head2; do
    (cd $W && $X timeout -k 5 120 taskset -c 2 perf stat -x, -r 5 -e $EV $D/r2/$a-p$p "${MF[@]}" -c "${MUSL[@]}") > $L/musl_perf_${a}_p$p.txt 2>&1
    echo "PERF $a p$p exit $?"
done; done
for a in main2 head2; do
    (cd $W && $X timeout -k 5 60 taskset -c 2 $D/r2/$a-buster-wf --perf-stages 5 $C/sqlite/sqlite3.c $W/ps_$a.o -w -I$C/sqlite) > $L/stages_sqlite3_$a.txt 2>&1
    echo "STAGES sqlite3 $a exit $?"
    (cd $RAD/raddebugger/build && $X timeout -k 5 120 taskset -c 2 $D/r2/$a-buster-wf --perf-stages 5 ../src/raddbg/raddbg_main.c $W/pr_$a.o "${RF[@]:1:23}") > $L/stages_raddbg_main_$a.txt 2>&1
    echo "STAGES raddbg $a exit $?"
done
rm -rf $W
echo ALL-DONE
