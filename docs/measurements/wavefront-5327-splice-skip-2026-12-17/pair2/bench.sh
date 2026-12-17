#!/usr/bin/env bash
# #5293 / PR #5346: main (972214c8) vs head, wf_bench --pair (after-itself ratio), 3 wf_pad placements per arm,
# one lock grant per run; then --perf-stages (LEX holds the skipped-group scan) on sqlite3.c and raddbg_main.c.
set -u
D=$HOME/buster-fast-bench/5327-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
RAD=$B/rad/raddebugger; HDR=$B/rad/headers
W=/dev/shm/5327-bench
export EXCLUSIVE_OWNER=claude-5327 EXCLUSIVE_TITLE="Wavefront #5293: main vs head timing" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5346
X=$HOME/buster-fast-bench/exclusive.sh
rm -rf $W; mkdir -p $W $D/logs
mapfile -t MUSL < $B/musl1336.list
mapfile -t LUA < $B/lua33.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
RT=/dev/shm/graft-4991/rad/raddebugger-tape-5b0d5f6; RB=$RT/raddebugger/build
# wf_gates' raddbg_main.c flags (tile gate), run from $RB
RF=(-w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
arms() { # name -- args; "@O@" in args is the arm's output
    local name=$1; shift; shift
    local out=(); local sep=0
    for label in base head; do for p in 0 1040 2112; do
        [ $sep -eq 1 ] && out+=(":::"); sep=1
        local a=(); for x in "$@"; do a+=("${x//@O@/$W/${name}_${label}_$p.o}"); done
        out+=("${label}-p$p" "$D/$label/buster-wf-cc-p$p" "${a[@]}")
    done; done
    printf '%s\0' "${out[@]}"
}
run() { # name reps bytes cwd -- args...
    local name=$1 reps=$2 bytes=$3 cwd=$4; shift 4
    mapfile -d '' -t A < <(arms "$name" "$@")
    (cd "$cwd" && $X timeout -k 5 1500 $D/wf_bench --reps $reps --bytes $bytes --raw $D/logs/$name.raw --pair -- "${A[@]}") > $D/logs/$name.txt 2>&1
    echo "RUN $name exit $?"
}
mkdir -p $W/musl $W/lua
run sqlite3 15 9507037 $W -- -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o @O@
run raddbg_main 15 0 $RB -- "${RF[@]}" -c ../src/raddbg/raddbg_main.c -o @O@
run lua33 15 0 $W/lua -- -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA[@]}"
run musl1336 9 0 $W/musl -- "${MF[@]}" -c "${MUSL[@]}"
$X timeout -k 5 600 $D/stages.sh > $D/logs/perf-stages.txt 2>&1
echo "RUN perf-stages exit $?"
rm -rf $W
echo ALL-DONE
