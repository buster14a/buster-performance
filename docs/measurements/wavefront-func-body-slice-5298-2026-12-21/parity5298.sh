#!/usr/bin/env bash
set -euo pipefail
W=$HOME/buster-fast-bench/5298-deepseek
inputs=$W/inputs
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
rad_build=$inputs/raddebugger/build
mkdir -p "$rad_build" "$W/parity"
rm -rf /dev/shm/parity5298; mkdir -p /dev/shm/parity5298
rad_inc=(-nostdinc -I../src -I../local)
for flag in $(pkg-config --cflags freetype2 2>/dev/null || true); do rad_inc+=("$flag"); done
rad_inc+=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
rad_flags=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 '-D__TIME__="00:00:00"' '-D__DATE__="Jan  1 2026"' "${rad_inc[@]}")
musl_files=()
declare -A musl_seen=()
for pass in 0 1; do
  while IFS= read -r sub; do
    dir="$sub"
    if [ "$pass" -eq 0 ]; then dir="$sub/x86_64"; fi
    [ -d "$dir" ] || continue
    while IFS= read -r file; do
      base="${file##*/}"
      if [ -z "${musl_seen[$base]:-}" ]; then musl_seen[$base]=1; musl_files+=("$file"); fi
    done < <(find "$dir" -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
  done < <(find "$corpus/libc/musl/src" -mindepth 1 -maxdepth 1 -type d | LC_ALL=C sort)
done
lua_files=()
while IFS= read -r file; do lua_files+=("$file"); done < <(find "$inputs/lua/src" -maxdepth 1 -type f -name '*.c' ! -name 'luac.c' | LC_ALL=C sort)
ct_files=()
while IFS= read -r file; do ct_files+=("$file"); done < <(find "$inputs/c-testsuite/tests/single-exec" -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
echo "counts musl=${#musl_files[@]} lua=${#lua_files[@]} ctest=${#ct_files[@]}"
musl_flags=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$corpus/libc/musl/arch/x86_64" "-I$corpus/libc/musl/arch/generic" "-I$corpus/musl-generated/obj/src/internal" "-I$corpus/libc/musl/src/include" "-I$corpus/libc/musl/src/internal" "-I$corpus/musl-generated/obj/include" "-I$corpus/libc/musl/include" -c)
lua_flags=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
for arm in base head; do
  BIN=$W/bin/$arm/buster-wf-cc-p0
  # single large units
  mkdir -p /dev/shm/parity5298/$arm/single
  (cd /dev/shm/parity5298/$arm/single && "$BIN" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$corpus/sqlite" "$corpus/sqlite/sqlite3.c" -o sqlite3.o)
  (cd /dev/shm/parity5298/$arm/single && "$BIN" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$corpus/sqlite" "$corpus/sqlite/shell.c" -o shell.o)
  for p in raddbg:raddbg/raddbg_main radbin:radbin/radbin_main lnk:linker/lnk; do
    name=${p%%:*}; unit=${p#*:}
    (cd "$rad_build" && "$BIN" "${rad_flags[@]}" "../src/$unit.c" -o "/dev/shm/parity5298/$arm/single/$name.o")
  done
  # batches
  mkdir -p /dev/shm/parity5298/$arm/lua /dev/shm/parity5298/$arm/musl /dev/shm/parity5298/$arm/ctest
  (cd /dev/shm/parity5298/$arm/lua && "$BIN" "${lua_flags[@]}" "${lua_files[@]}" >/dev/null)
  (cd /dev/shm/parity5298/$arm/musl && "$BIN" "${musl_flags[@]}" "${musl_files[@]}" >/dev/null)
  (cd /dev/shm/parity5298/$arm/ctest && "$BIN" -w -c "${ct_files[@]}" >/dev/null)
  for d in single lua musl ctest; do
    (cd /dev/shm/parity5298/$arm/$d && LC_ALL=C find . -maxdepth 1 -name '*.o' -printf '%f\n' | sort | xargs sha256sum) > "$W/parity/${arm}_${d}.sha256"
  done
done
tot=0; bad=0
for d in single lua musl ctest; do
  n=$(wc -l < "$W/parity/base_${d}.sha256")
  if diff -u "$W/parity/base_${d}.sha256" "$W/parity/head_${d}.sha256" > "$W/parity/diff_${d}.txt"; then
    echo "PARITY OK   $d ($n objects)"
  else
    echo "PARITY DIFF $d ($n objects)"; head -10 "$W/parity/diff_${d}.txt"; bad=$((bad+1))
  fi
  tot=$((tot+n))
done
echo "=== PARITY: $tot objects, $bad groups differed ==="
rm -rf /dev/shm/parity5298
[ "$bad" -eq 0 ]
