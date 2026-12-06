#!/bin/bash
# run-rad.sh NAME: the RAD Debugger's five units (3743-claude-rad's snapshot, raddebugger-tape-5b0d5f6, its own
# options with absolute paths), whose main files are small (radbin_main.c 2.6 KB, raddbg_server_main.c 25.6 KB,
# metagen_main.c 27 KB, raddbg_main.c 44 KB) but which include the whole program: where a main file's size and a unit's
# size part. One thread, main's pipe (the thread from the first window), K's (the thread after the generator's first
# window: alone-env.patch's binary at BUSTER_TAPE_PIPE_ALONE=1) and the plain threshold at 32 KB (threshold.patch's
# binary), each on CPU 3 alone (one thread), 3 and 11, 3 and 4, and every online CPU. A census first: each binary's
# objects and reasons against main's one-thread ones (lnk.c's object holds __TIME__: its bytes are compared apart).
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
name=$1
kit=$HOME/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
b=$kit/raddebugger/build
rad_flags="--tape -c -w -O0 -std=gnu17 --target=x86_64-linux-gnu -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 --predefines $kit/predefines.h -nostdinc -I$kit/raddebugger/src -I$kit/raddebugger/local -I$kit/headers/gui/freetype2 -I$kit/headers/gui/libpng16 -isystem $kit/headers/gui -isystem $kit/headers/clang -isystem $kit/headers/system"
units="metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk raddbg/raddbg_main"
for label in main kenv thr; do
    for mode in one pipe; do
        cc="$T/bin/$label"
        [ $mode = pipe ] && cc="$cc --tape-pipe"
        for u in $units; do echo "$cc $rad_flags $kit/raddebugger/src/$u.c -o $(basename $u).o"; done > $W/lists/rad.$label.$mode
    done
done
r=$W/results/$name/census-rad
mkdir -p $r
census()
{
    snapshot before
    local label mode o log
    for label in main kenv thr; do
        for mode in one pipe; do
            o=$T/census/$name/rad/$label.$mode
            rm -rf "${o:?}"
            mkdir -p $o
            log=$T/census/$name/rad.$label.$mode.bails
            : > $log
            env BUSTER_TAPE_PIPE_ALONE=1 BUSTER_TAPE_PIPE_MIN_BYTES=32768 BUSTER_TEST_TAPE_BAILS=$log taskset -c 3,11 $W/runlist -C $o -s $r/rad.$label.$mode.status $W/lists/rad.$label.$mode > /dev/null
            sed "s|$T/bin/[^ ]*||" $log > $r/rad.$label.$mode.bails
        done
    done
    snapshot after
}
export -f census snapshot
export W T r name
$LOCK timeout -k 15 300 bash -c census > $r/hold.log 2>&1
for label in main kenv thr; do
    for mode in one pipe; do
        [ $label.$mode = main.one ] && continue
        a=$T/census/$name/rad/main.one c=$T/census/$name/rad/$label.$mode
        objects=""
        for f in $(ls $a); do
            if cmp -s $a/$f $c/$f; then objects="$objects $f:same"; else objects="$objects $f:DIFFER($(cmp -l $a/$f $c/$f | wc -l) bytes)"; fi
        done
        reasons=$(cmp -s <(sort $r/rad.main.one.bails) <(sort $r/rad.$label.$mode.bails) && echo same || echo DIFFER)
        statuses=$(cmp -s <(cut -d' ' -f1,2 $r/rad.main.one.status) <(cut -d' ' -f1,2 $r/rad.$label.$mode.status) && echo same || echo DIFFER)
        echo "rad $label.$mode against main.one: objects$objects; reasons $reasons ($(wc -l < $r/rad.$label.$mode.bails) lines), statuses $statuses"
    done
done | tee $r/compare.txt
for f in $T/census/$name/rad/main.one/*.o; do echo "$(basename $f) $(LC_ALL=C readelf -p .comment $f 2>/dev/null | grep -o 'buster.*' | head -1)"; done > $r/comments.txt
rm -rf "${T:?}/census/$name"
echo census-done $(date -Is)
all=0-9,11-15
configs=(main:one:3 main:one:3,11 main:one:3,4 main:one:$all main:pipe:3,11 main:pipe:3,4 main:pipe:$all)
configs+=(kenv:pipe:3,11:BUSTER_TAPE_PIPE_ALONE=1 kenv:pipe:3,4:BUSTER_TAPE_PIPE_ALONE=1 kenv:pipe:$all:BUSTER_TAPE_PIPE_ALONE=1)
configs+=(thr:pipe:3,11:BUSTER_TAPE_PIPE_MIN_BYTES=32768 thr:pipe:3,4:BUSTER_TAPE_PIPE_MIN_BYTES=32768 thr:pipe:$all:BUSTER_TAPE_PIPE_MIN_BYTES=32768)
./compile-job2.sh $name rad 9 "${configs[@]}"
./summarize.sh $name > $W/results/$name/summary.tsv
echo all-done $(date -Is)
