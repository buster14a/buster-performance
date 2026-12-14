#!/bin/bash
# run-nopic.sh COMPILER OUT.tsv: run.sh's units in their first configuration each, with -fno-pic, where x86_lea_sym's
# choice between the GOT and a PC-relative address follows whether the symbol is defined yet (check 2).
set -uo pipefail
P=$(realpath "$1"); out=$(realpath -m "$2")
here=$(cd "$(dirname "$0")" && pwd)
B=${B:-/home/user/buster}; C=${C:-/home/user/work/corpus}
L=${L:-/home/user/work/lua/lua-5.4.8/src}; T=${T:-/home/user/buster/build/c-testsuite/tests/single-exec}
M=$C/libc/musl
jobs=${EQUIV_JOBS:-4}
tmp=$(mktemp)
{
  cd "$B" && git ls-files 'tests/*.c' 'tests/**/*.c' | sed "s|^|$B/|" | xargs -P "$jobs" -I{} "$here/one.sh" "$P" tests-nopic {} -fno-pic
  ls "$T"/*.c | xargs -P "$jobs" -I{} "$here/one.sh" "$P" c-testsuite-nopic {} -fno-pic
  ls "$L"/*.c | xargs -P "$jobs" -I{} "$here/one.sh" "$P" lua-nopic {} -fno-pic
  mflags=(-fno-pic -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$M/arch/x86_64" -I "$M/arch/generic" -I "$C/musl-generated/obj/src/internal" -I "$M/src/include" -I "$M/src/internal" -I "$C/musl-generated/obj/include" -I "$M/include")
  ls "$M"/src/*/*.c "$M"/src/*/x86_64/*.c | xargs -P "$jobs" -I{} "$here/one.sh" "$P" musl-nopic {} "${mflags[@]}"
  sflags=(-fno-pic --lanes 1 --predefines "$C/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$C/headers/usr/lib/clang/23/include" -isystem "$C/headers/usr/local/include" -isystem "$C/headers/usr/include")
  "$here/one.sh" "$P" sqlite-nopic "$C/sqlite/sqlite3.c" "${sflags[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$C/sqlite"
  "$here/one.sh" "$P" sqlite-nopic "$C/sqlite/shell.c" "${sflags[@]}" "-I$C/sqlite"
} > "$tmp"
sort "$tmp" > "$out"; rm -f "$tmp"
awk -F'\t' '{n[$1" "$6]++} END{for(k in n) print k, n[k]}' "$out" | sort
