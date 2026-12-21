#!/bin/bash
# buster#5577 A/B: main vs head buster-wf-cc, instructions and cycles (user+kernel) on sqlite3.c, raddbg_main.c and Lua's 33 units.
set -u
D=$HOME/buster-fast-bench/5577-claude
cd "$D" || exit 1
./z5-main --version > /dev/null 2>&1; ./z5-head -c -w g1.c -o /dev/shm/5577-g1.o || exit 1
R=$D/inputs/raddebugger
FT=$(pkg-config --cflags freetype2 2>/dev/null)
RD=$(clang -print-resource-dir)
RADF="-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $FT -isystem $RD/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include"
run_unit()
{
    # $1 arm, $2 label, rest: args
    local arm=$1 label=$2
    shift 2
    perf stat -x, -e instructions,cycles -o /dev/shm/5577-perf.txt taskset -c 2 ./z5-$arm "$@" > /dev/null 2>&1
    local st=$?
    local ins=$(grep ',instructions' /dev/shm/5577-perf.txt | cut -d, -f1)
    local cyc=$(grep ',cycles' /dev/shm/5577-perf.txt | cut -d, -f1)
    echo "$label $arm $st $ins $cyc"
}
for f in inputs/corpus/sqlite/sqlite3.c inputs/lua/src/lvm.c; do run_unit main warm -c -w $f -o /dev/shm/5577-w.o; done
for round in 1 2 3 4 5 6 7 8 9 10 11; do
    if [ $((round % 2)) -eq 1 ]; then arms="main head"; else arms="head main"; fi
    for arm in $arms; do
        run_unit $arm sqlite -c -w -Iinputs/corpus/sqlite inputs/corpus/sqlite/sqlite3.c -o /dev/shm/5577-$arm-sq.o
        (cd $R/build && run_unit_rad() { :; }; perf stat -x, -e instructions,cycles -o /dev/shm/5577-perf.txt taskset -c 2 $D/z5-$arm -c -w $RADF ../src/raddbg/raddbg_main.c -o /dev/shm/5577-$arm-rad.o > /dev/null 2>&1; st=$?; echo "rad $arm $st $(grep ',instructions' /dev/shm/5577-perf.txt | cut -d, -f1) $(grep ',cycles' /dev/shm/5577-perf.txt | cut -d, -f1)")
        tot_i=0; tot_c=0; bad=0
        for f in inputs/lua/src/*.c; do
            perf stat -x, -e instructions,cycles -o /dev/shm/5577-perf.txt taskset -c 2 ./z5-$arm -c -w $f -o /dev/shm/5577-$arm-lua.o > /dev/null 2>&1 || bad=$((bad + 1))
            tot_i=$((tot_i + $(grep ',instructions' /dev/shm/5577-perf.txt | cut -d, -f1)))
            tot_c=$((tot_c + $(grep ',cycles' /dev/shm/5577-perf.txt | cut -d, -f1)))
        done
        echo "lua $arm $bad $tot_i $tot_c"
    done
done
cmp /dev/shm/5577-main-sq.o /dev/shm/5577-head-sq.o && echo "sqlite objects identical"
rm -f /dev/shm/5577-*
