#!/usr/bin/env bash
# #5310 / PR #5333: main vs head, wf_bench --pair, 3 wf_pad placements per arm, one lock grant per run.
set -u
D=/home/david/buster-fast-bench/5328-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
RAD=/dev/shm/graft-4991/rad/raddebugger-tape-5b0d5f6
W=/dev/shm/5328-bench
export EXCLUSIVE_OWNER=claude-5310 EXCLUSIVE_TITLE="Wavefront #5310: main vs head timing" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5333
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W $D/logs
mapfile -t LUA < $B/lua33.list
mapfile -t MUSL < $B/musl1336.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
RF=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/raddbg/raddbg_main.c)
arms() { # $1 = name, rest = args after the driver ("@O@" is replaced by the arm's output)
    local name=$1; shift; local out=(); local sep=0
    for arm in base head; do for p in 64 1040 2112; do
        [ $sep -eq 1 ] && out+=(":::"); sep=1
        local a=(); for x in "$@"; do a+=("${x//@O@/$W/${name}_${arm}_$p.o}"); done
        out+=("${arm}-p$p" "$D/$arm/buster-wf-cc-p$p" "${a[@]}")
    done; done
    printf '%s\0' "${out[@]}"
}
run() { # name reps bytes cwd args...
    local name=$1 reps=$2 bytes=$3 cwd=$4; shift 4
    mapfile -d '' -t A < <(arms "$name" "$@")
    (cd "$cwd" && $X $D/wf_bench --reps $reps --bytes $bytes --raw $D/logs/$name.raw --pair -- "${A[@]}") > $D/logs/$name.txt 2>&1
    echo "RUN $name exit $?"
}
run sqlite3 15 9507037 $W -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o @O@
run raddbg_main 11 0 $RAD/raddebugger/build "${RF[@]}" -o @O@
run lua33 11 0 $W -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA[@]}"
run musl1336 9 0 $W "${MF[@]}" -c "${MUSL[@]}"
# Per-stage counters, buster-wf --perf-stages (single units), one grant each.
ps() { # name cwd in flags...
    local name=$1 cwd=$2 in=$3; shift 3
    for arm in base head; do
        (cd "$cwd" && $X taskset -c 2 $D/$arm/buster-wf --perf-stages 5 "$in" $W/ps_${name}_$arm.o "$@") > $D/logs/stages_${name}_$arm.txt 2>&1
        echo "STAGES $name $arm exit $?"
    done
}
ps sqlite3 $W $C/sqlite/sqlite3.c -w -I$C/sqlite
ps raddbg_main $RAD/raddebugger/build ../src/raddbg/raddbg_main.c "${RF[@]:1:22}"
ps lvm $W "$(printf '%s\n' "${LUA[@]}" | grep '/lvm.c$')" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
ps lparser $W "$(printf '%s\n' "${LUA[@]}" | grep '/lparser.c$')" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
rm -rf $W
echo ALL-DONE
