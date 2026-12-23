#!/usr/bin/bash
# main and this change on the RAD Debugger's raddbg_main.c, whose designated tables use the initializer walk most: buster-wf-cc at five placements.
cd "$(dirname "$0")/raddebugger/build"
export EXCLUSIVE_OWNER=claude-6113 EXCLUSIVE_TITLE='Wavefront: initializer walk (#6113), 1% gate' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6113
F="$(cat ../../flags)"; export F
"$HOME/buster-fast-bench/exclusive.sh" timeout -k 3 118 /usr/bin/bash -c '
    C=../../../cc; f=../src/raddbg/raddbg_main.c
    for n in 0 16 32 48 1040; do
        echo "== raddbg p$n"
        $C/wf_bench --cpu 2 --reps 11 --copies 4 --copy-dir /dev/shm --raw /dev/null --pair -- main $C/main-$n $F $f -o ../../m.o ::: head $C/head-$n $F $f -o ../../h.o ::: main-again $C/main-$n $F $f -o ../../n.o || exit 1
        cmp ../../m.o ../../h.o && echo "objects identical"
    done
    for a in main head; do
        echo "== raddbg $a counters"
        taskset -c 2 perf stat -r 5 -x, -e instructions:u,branch-misses:u $C/$a-0 $F $f -o ../../c.o 2>&1
    done' > ../../../gate-raddbg.log 2>&1
echo "raddbg exit $?" >> ../../../rad.txt
