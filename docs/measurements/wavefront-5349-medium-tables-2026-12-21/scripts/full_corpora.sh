#!/bin/bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5349-deepseek"
BL="$ROOT/bin/base/buster-wf-cc"
HL="$ROOT/bin/head/buster-wf-cc"
B="$ROOT/bin/wf_bench"
IN="$ROOT/inputs"
CORPUS="$IN/corpus"
RAD="$IN/raddebugger"
OUT="$ROOT/results"
CD=/dev/shm/5349-corpora
rm -rf "$CD"; mkdir -p "$OUT" "$CD/base" "$CD/head" "$CD/cwd-base" "$CD/cwd-head" "$CD/run"

# Build file lists matching the 9700x workflow.
mapfile -t lua_files < <(find "$IN/lua/src" -maxdepth 1 -type f -name '*.c' ! -name 'luac.c' | LC_ALL=C sort)
[ "${#lua_files[@]}" -eq 33 ]
declare -A musl_seen=()
musl_files=()
for pass in 0 1; do
  while IFS= read -r sub; do
    dir="$sub"
    [ "$pass" -eq 0 ] && dir="$sub/x86_64"
    [ -d "$dir" ] || continue
    while IFS= read -r file; do
      base="${file##*/}"
      if [ -z "${musl_seen[$base]:-}" ]; then
        musl_seen[$base]=1
        musl_files+=("$file")
      fi
    done < <(find "$dir" -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
  done < <(find "$CORPUS/libc/musl/src" -mindepth 1 -maxdepth 1 -type d | LC_ALL=C sort)
done
[ "${#musl_files[@]}" -eq 1336 ]

rad_tree="$RAD"; [ -d "$IN/raddebugger" ] && rad_tree="$IN/raddebugger"
rad_build="$rad_tree/build"
mkdir -p "$rad_build"
rad_inc=(-nostdinc -I../src -I../local)
freetype_cflags="$(pkg-config --cflags freetype2 2>/dev/null || true)"
for flag in $freetype_cflags; do rad_inc+=("$flag"); done
clang_resource="$("$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang" -print-resource-dir)"
rad_inc+=(-isystem "$clang_resource/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
rad_flags=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "${rad_inc[@]}")

# 1. Object parity base vs head.
echo "===== PARITY"
parity_one() {
  local label="$1"; shift
  local bdir="$CD/base/$label" hdir="$CD/head/$label"
  mkdir -p "$bdir" "$hdir"
  "$BL" "$@" -o "$bdir/out.o"
  "$HL" "$@" -o "$hdir/out.o"
  cmp "$bdir/out.o" "$hdir/out.o"
  echo "parity $label OK $(stat -c%s "$hdir/out.o") bytes"
}
parity_one sqlite3 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c"
parity_one shell -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$CORPUS/sqlite" "$CORPUS/sqlite/shell.c"
parity_one hello -w -c "$ROOT/bench/hello.c"
parity_one med16 -w -c "$ROOT/bench/med16.c"
parity_one med48 -w -c "$ROOT/bench/med48.c"
parity_lua_base=("$CD/cwd-base" "$CD/cwd-head")
rm -rf "${parity_lua_base[@]}"; mkdir -p "${parity_lua_base[@]}"
( cd "$CD/cwd-base" && "$BL" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua_files[@]}" )
( cd "$CD/cwd-head" && "$HL" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua_files[@]}" )
for f in "${lua_files[@]}"; do b="${f##*/}"; b="${b%.c}.o"; cmp "$CD/cwd-base/$b" "$CD/cwd-head/$b"; done
echo "parity lua33 OK (33 objects)"
rm -rf "${parity_lua_base[@]}"; mkdir -p "${parity_lua_base[@]}"
( cd "$CD/cwd-base" && "$BL" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$CORPUS/libc/musl/arch/x86_64" "-I$CORPUS/libc/musl/arch/generic" "-I$CORPUS/musl-generated/obj/src/internal" "-I$CORPUS/libc/musl/src/include" "-I$CORPUS/libc/musl/src/internal" "-I$CORPUS/musl-generated/obj/include" "-I$CORPUS/libc/musl/include" -c "${musl_files[@]}" )
( cd "$CD/cwd-head" && "$HL" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$CORPUS/libc/musl/arch/x86_64" "-I$CORPUS/libc/musl/arch/generic" "-I$CORPUS/musl-generated/obj/src/internal" "-I$CORPUS/libc/musl/src/include" "-I$CORPUS/libc/musl/src/internal" "-I$CORPUS/musl-generated/obj/include" "-I$CORPUS/libc/musl/include" -c "${musl_files[@]}" )
cnt=0
for f in "${musl_files[@]}"; do b="${f##*/}"; b="${b%.c}.o"; cmp "$CD/cwd-base/$b" "$CD/cwd-head/$b"; cnt=$((cnt+1)); done
echo "parity musl$cnt OK"
for unit in raddbg/raddbg_main.c radbin/radbin_main.c linker/lnk.c; do
  lbl="${unit##*/}"; lbl="${lbl%.c}"
  ( cd "$rad_build" && "$BL" "${rad_flags[@]}" "../src/$unit" -o "$CD/base/$lbl.o" )
  ( cd "$rad_build" && "$HL" "${rad_flags[@]}" "../src/$unit" -o "$CD/head/$lbl.o" )
  cmp "$CD/base/$lbl.o" "$CD/head/$lbl.o"
  echo "parity $lbl OK $(stat -c%s "$CD/head/$lbl.o") bytes"
done

# 2. Paired cold wf_bench --pair over all 7 corpora.
run_pair() {
  local label="$1" bytes="$2" cwd="$3"; shift 3
  echo "===== PAIR $label bytes=$bytes $(date -u +%T)"
  "$B" --cpu 2 --reps 15 --repeat 2 --sibling-max 2 --bytes "$bytes" -C "$cwd" --copies 4 --copy-dir "$CD/run" --raw "$OUT/pair-full-$label.raw" --pair -- \
    base "$BL" "$@" ::: head "$HL" "$@"
}
mkdir -p "$CD/run/sqlite" "$CD/run/lua" "$CD/run/musl" "$CD/run/rad"
run_pair sqlite3 9507037 "$CD/run/sqlite" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "$CD/run/sqlite/sqlite3.o"
run_pair shell 0 "$CD/run/sqlite" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o "$CD/run/sqlite/shell.o"
run_pair lua33 0 "$CD/run/lua" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua_files[@]}"
run_pair musl1336 0 "$CD/run/musl" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$CORPUS/libc/musl/arch/x86_64" "-I$CORPUS/libc/musl/arch/generic" "-I$CORPUS/musl-generated/obj/src/internal" "-I$CORPUS/libc/musl/src/include" "-I$CORPUS/libc/musl/src/internal" "-I$CORPUS/musl-generated/obj/include" "-I$CORPUS/libc/musl/include" -c "${musl_files[@]}"
run_pair raddbg 0 "$rad_build" "${rad_flags[@]}" ../src/raddbg/raddbg_main.c -o "$CD/run/rad/raddbg.o"
run_pair radbin 0 "$rad_build" "${rad_flags[@]}" ../src/radbin/radbin_main.c -o "$CD/run/rad/radbin.o"
run_pair lnk 0 "$rad_build" "${rad_flags[@]}" ../src/linker/lnk.c -o "$CD/run/rad/lnk.o"
rm -rf "$CD"
echo "===== DONE $(date -u +%T)"
