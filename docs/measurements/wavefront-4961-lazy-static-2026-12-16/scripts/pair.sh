#!/bin/bash
# usage: pair.sh BASE CAND SET [REPS] [PLACEMENTS]  -> paired cold wf_bench, base vs cand, per code placement
set -uo pipefail
D=~/buster-fast-bench/4961-session
B="$1"; N="$2"; SET="$3"; REPS="${4:-}"; PLS="${5:-0 1040 2096}"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD=$D/corpora/rad/raddebugger/build
RAD_FLAGS=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c)
OUT=/dev/shm/wfs_pair_$$; mkdir -p $OUT
echo "## $(date -u +%FT%TZ) pair $B vs $N set=$SET"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -4
run() { # label bytes reps cwd -- args (with @O@ replaced by per-arm output)
  local label="$1" bytes="$2" reps="$3" cwd="$4"; shift 4
  for p in $PLS; do
    local a=() b=()
    for x in "$@"; do a+=("${x//@O@/$OUT/a.o}"); b+=("${x//@O@/$OUT/b.o}"); done
    echo "-- $label p$p"
    (cd "$cwd" && $D/bin/wf_bench --reps "$reps" --bytes "$bytes" --pair -- base $D/bin/$B-cc-p$p "${a[@]}" ::: cand $D/bin/$N-cc-p$p "${b[@]}") 2>&1 | grep -v "^$" | tail -6
  done
}
case "$SET" in
  sq) run sqlite3.c 9507037 "${REPS:-25}" $C/sqlite -c -w -I. sqlite3.c -o @O@ ;;
  sh) run shell.c 1182638 "${REPS:-15}" $C/sqlite -c -w -I. shell.c -o @O@ ;;
  rad) run raddbg_main.c 35509826 "${REPS:-7}" $RAD "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o @O@ ;;
  radbin) run radbin_main.c 10258136 "${REPS:-11}" $RAD "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o @O@ ;;
  lnk) run lnk.c 11155298 "${REPS:-11}" $RAD "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o @O@ ;;
  lua) mkdir -p $OUT/l; run lua_batch 702440 "${REPS:-11}" $OUT/l -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls $D/corpora/lua-src/*.c | grep -v /luac.c | tr '\n' ' ') ;;
  musl) mkdir -p $OUT/m; run musl_batch 1440360 "${REPS:-7}" $OUT/m "${MUSL_FLAGS[@]}" $(cat ~/buster-fast-bench/5098-neon/musl_files.txt | tr '\n' ' ') ;;
esac
cat /proc/loadavg
rm -rf $OUT
