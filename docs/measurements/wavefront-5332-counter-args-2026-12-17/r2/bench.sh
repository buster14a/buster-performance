#!/usr/bin/env bash
# #5332: main (d2ca3f78) vs head, wf_bench --pair (after-itself ratio), 3 wf_pad placements per arm,
# --perf-stages per arm; one lock grant per build or run.
set -u
R=/home/david/buster-fast-bench/5332-claude/r2
D=$R/perf
CL=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
RAD=/dev/shm/graft-4991/rad/raddebugger-tape-5b0d5f6
W=/dev/shm/5332-r2-bench
export EXCLUSIVE_OWNER=claude-5332 EXCLUSIVE_TITLE="Wavefront #5332: main vs head timing" EXCLUSIVE_LINK=${LINK:-https://github.com/buster14a/buster/issues/5332}
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W $D/logs
"$CL" --version | head -1 > $D/logs/clang.txt
build() { # arm
    local arm=$1 o=$D/$1
    mkdir -p $o
    cd $R/$arm || return 1
    $X bash -c "
      set -e
      $CL -O3 -march=znver5 -fno-strict-aliasing -Isrc -c tools/wavefront/wf_cc.c -o $o/wf_cc.o
      for p in 64 1040 2112; do
        $CL -O2 -c -DWF_PAD_BYTES=\$p tools/wavefront/wf_pad.c -o $o/pad-\$p.o
        $CL -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start $o/pad-\$p.o $o/wf_cc.o -o $o/buster-wf-cc-p\$p
        nm -n $o/buster-wf-cc-p\$p | grep -E ' [tT] wf_' > $o/nm-p\$p.txt
      done
      $CL -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc tools/wavefront/wf_driver.c -o $o/buster-wf -lm
    " > $D/logs/build_$arm.txt 2>&1
    echo "BUILD $arm exit $?"
}
build base
build head
(cd $R/base && $CL -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o $D/wf_bench -lm) || exit 1
# Same objects from both arms on the timed inputs.
mapfile -t LUA < $B/lua33.list
mapfile -t MUSL < $B/musl1336.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
RF=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/raddbg/raddbg_main.c)
for arm in base head; do
  $D/$arm/buster-wf-cc-p64 -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o $W/obj_sqlite_$arm.o
  (cd $RAD/raddebugger/build && $D/$arm/buster-wf-cc-p64 "${RF[@]}" -o $W/obj_rad_$arm.o)
done
cmp $W/obj_sqlite_base.o $W/obj_sqlite_head.o && echo "OBJ sqlite3 same"
cmp $W/obj_rad_base.o $W/obj_rad_head.o && echo "OBJ raddbg_main same"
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
ps() { # name cwd in flags...
    local name=$1 cwd=$2 in=$3; shift 3
    for arm in base head; do
        (cd "$cwd" && $X taskset -c 2 $D/$arm/buster-wf --perf-stages 5 "$in" $W/ps_${name}_$arm.o "$@") > $D/logs/stages_${name}_$arm.txt 2>&1
        echo "STAGES $name $arm exit $?"
    done
}
ps sqlite3 $W $C/sqlite/sqlite3.c -w -I$C/sqlite
ps raddbg_main $RAD/raddebugger/build ../src/raddbg/raddbg_main.c "${RF[@]:1:23}"
ps lvm $W "$(printf '%s\n' "${LUA[@]}" | grep '/lvm.c$')" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
ps lparser $W "$(printf '%s\n' "${LUA[@]}" | grep '/lparser.c$')" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
ps musl_vfprintf $W $C/libc/musl/src/stdio/vfprintf.c "${MF[@]}"
rm -rf $W
echo ALL-DONE
