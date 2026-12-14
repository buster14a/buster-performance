#!/bin/bash
# run.sh COMPILER OUT.tsv: every corpus unit through COMPILER's default -c, sorted (one.sh's lines). The units of
# buster-performance direct-tobody-3592-2026-11-28/scripts/equiv-run-O2.sh (tests/, c-testsuite and Lua, each also at
# -O2 and Lua by its Makefile's flags; musl by -std=c99 and gnu99; sqlite3.c and shell.c in 14 configurations), with
# this container's paths: the frozen corpus by tools/ci/fetch-corpus.sh, c-testsuite at AGENTS.md's commit, Lua 5.4.8
# from lua.org (sha256 4f18ddae...530629ae).
set -uo pipefail
P=$(realpath "$1"); out=$(realpath -m "$2")
here=$(cd "$(dirname "$0")" && pwd)
B=${B:-/home/user/buster}; C=${C:-/home/user/work/corpus}
L=${L:-/home/user/work/lua/lua-5.4.8/src}; T=${T:-/home/user/buster/build/c-testsuite/tests/single-exec}
M=$C/libc/musl
jobs=${EQUIV_JOBS:-4}
tmp=$(mktemp)
{
  cd "$B" && git ls-files 'tests/*.c' 'tests/**/*.c' | sed "s|^|$B/|" | xargs -P "$jobs" -n 1 "$here/one.sh" "$P" tests
  ls "$T"/*.c | xargs -P "$jobs" -n 1 "$here/one.sh" "$P" c-testsuite
  ls "$L"/*.c | xargs -P "$jobs" -n 1 "$here/one.sh" "$P" lua
  ls "$L"/*.c | xargs -P "$jobs" -I{} "$here/one.sh" "$P" lua-O2 {} -std=gnu99 -O2 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
  cd "$B" && git ls-files "tests/*.c" "tests/**/*.c" | sed "s|^|$B/|" | xargs -P "$jobs" -I{} "$here/one.sh" "$P" tests-O2 {} -O2
  ls "$T"/*.c | xargs -P "$jobs" -I{} "$here/one.sh" "$P" c-testsuite-O2 {} -O2
  mflags=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$M/arch/x86_64" -I "$M/arch/generic" -I "$C/musl-generated/obj/src/internal" -I "$M/src/include" -I "$M/src/internal" -I "$C/musl-generated/obj/include" -I "$M/include")
  ls "$M"/src/*/*.c "$M"/src/*/x86_64/*.c | xargs -P "$jobs" -I{} "$here/one.sh" "$P" musl {} "${mflags[@]}"
  mflags[0]=-std=gnu99
  ls "$M"/src/*/*.c "$M"/src/*/x86_64/*.c | xargs -P "$jobs" -I{} "$here/one.sh" "$P" musl-gnu99 {} "${mflags[@]}"
  sflags=(--lanes 1 --predefines "$C/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$C/headers/usr/lib/clang/23/include" -isystem "$C/headers/usr/local/include" -isystem "$C/headers/usr/include")
  "$here/one.sh" "$P" sqlite "$C/sqlite/sqlite3.c" "${sflags[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$C/sqlite"
  "$here/one.sh" "$P" sqlite "$C/sqlite/shell.c" "${sflags[@]}" "-I$C/sqlite"
  "$here/one.sh" "$P" sqlite-host "$C/sqlite/sqlite3.c" "-I$C/sqlite"
  "$here/one.sh" "$P" sqlite-host "$C/sqlite/shell.c" "-I$C/sqlite"
  for fl in -fno-pic -funsigned-char -fno-asynchronous-unwind-tables -O2 -DSQLITE_DEBUG -w -std=c23 -DSQLITE_ENABLE_FTS5 -DSQLITE_ENABLE_FTS3 -DSQLITE_THREADSAFE=0; do
    "$here/one.sh" "$P" "sqlite[$fl]" "$C/sqlite/sqlite3.c" "$fl" "-I$C/sqlite"
  done
} > "$tmp"
sort "$tmp" > "$out"; rm -f "$tmp"
awk -F'\t' '{n[$1" "$6]++} END{for(k in n) print k, n[k]}' "$out" | sort
