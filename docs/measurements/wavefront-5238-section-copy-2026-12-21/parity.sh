#!/bin/bash
set -euo pipefail
D=~/buster-fast-bench/5238-deepseek
IN=$D/inputs
BASE=$D/buster-wf-cc-base3
HEAD=$D/buster-wf-cc-head3
OUT=/dev/shm/wf_parity_5238
rm -rf "$OUT"; mkdir -p "$OUT/base" "$OUT/head" "$OUT/batch_base" "$OUT/batch_head"
BASE_SHA=$(sha256sum "$BASE" | awk "{print \$1}"); HEAD_SHA=$(sha256sum "$HEAD" | awk "{print \$1}")
echo "base=$BASE_SHA head=$HEAD_SHA"
# Single large units on tmpfs (mapped path) and btrfs (slab path)
for name in sqlite3 shell; do
  $BASE -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I "$IN/corpus/sqlite" "$IN/corpus/sqlite/$name.c" -o "$OUT/base/$name.o"
  $HEAD -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I "$IN/corpus/sqlite" "$IN/corpus/sqlite/$name.c" -o "$OUT/head/$name.o"
  cmp "$OUT/base/$name.o" "$OUT/head/$name.o"; echo "identical $name"
done
cd "$D/rad/build"
FREETYPE="$(pkg-config --cflags freetype2 2>/dev/null)"
RES="$(clang -print-resource-dir)"
FLAGS=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" "-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103" -nostdinc -I../src -I../local $FREETYPE -isystem "$RES/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
for spec in "raddbg:../src/raddbg/raddbg_main.c" "radbin:../src/radbin/radbin_main.c" "lnk:../src/linker/lnk.c"; do
  name=${spec%%:*}; unit=${spec#*:}
  $BASE "${FLAGS[@]}" "$unit" -o "$OUT/base/$name.o"
  $HEAD "${FLAGS[@]}" "$unit" -o "$OUT/head/$name.o"
  cmp "$OUT/base/$name.o" "$OUT/head/$name.o"; echo "identical $name"
done
# Batches (slab path): lua33, musl1336, ctest220
lua=(); while IFS= read -r f; do lua+=("$f"); done < <(find "$IN/lua/src" -maxdepth 1 -type f -name "*.c" ! -name "luac.c" | LC_ALL=C sort)
[ "${#lua[@]}" -eq 33 ]
(cd "$OUT/batch_base" && $BASE -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}")
(cd "$OUT/batch_head" && $HEAD -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}")
for f in "${lua[@]}"; do b=$(basename "$f" .c); cmp "$OUT/batch_base/$b.o" "$OUT/batch_head/$b.o"; done; echo "identical lua33"
musl=(); declare -A seen=()
for pass in 0 1; do
  while IFS= read -r sub; do
    dir="$sub"; [ "$pass" -eq 0 ] && dir="$sub/x86_64"; [ -d "$dir" ] || continue
    while IFS= read -r f; do b="${f##*/}"; if [ -z "${seen[$b]:-}" ]; then seen[$b]=1; musl+=("$f"); fi; done < <(find "$dir" -maxdepth 1 -type f -name "*.c" | LC_ALL=C sort)
  done < <(find "$IN/corpus/libc/musl/src" -mindepth 1 -maxdepth 1 -type d | LC_ALL=C sort)
done
[ "${#musl[@]}" -eq 1336 ]
MFLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$IN/corpus/libc/musl/arch/x86_64" "-I$IN/corpus/libc/musl/arch/generic" "-I$IN/corpus/musl-generated/obj/src/internal" "-I$IN/corpus/libc/musl/src/include" "-I$IN/corpus/libc/musl/src/internal" "-I$IN/corpus/musl-generated/obj/include" "-I$IN/corpus/libc/musl/include")
(cd "$OUT/batch_base" && $BASE "${MFLAGS[@]}" -c "${musl[@]}")
(cd "$OUT/batch_head" && $HEAD "${MFLAGS[@]}" -c "${musl[@]}")
for f in "${musl[@]}"; do b=$(basename "$f" .c); cmp "$OUT/batch_base/$b.o" "$OUT/batch_head/$b.o"; done; echo "identical musl1336"
ct=(); while IFS= read -r f; do ct+=("$f"); done < <(find "$IN/c-testsuite/tests/single-exec" -maxdepth 1 -type f -name "*.c" | LC_ALL=C sort)
[ "${#ct[@]}" -eq 220 ]
(cd "$OUT/batch_base" && $BASE -w -c "${ct[@]}")
(cd "$OUT/batch_head" && $HEAD -w -c "${ct[@]}")
for f in "${ct[@]}"; do b=$(basename "$f" .c); cmp "$OUT/batch_base/$b.o" "$OUT/batch_head/$b.o"; done; echo "identical ctest220"
# Also slab path for raddbg on btrfs
$BASE "${FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$OUT/base/raddbg_btrfs.o"
$HEAD "${FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$OUT/head/raddbg_btrfs.o"
cmp "$OUT/base/raddbg_btrfs.o" "$OUT/head/raddbg_btrfs.o"; echo "identical raddbg btrfs"
rm -rf "$OUT"
