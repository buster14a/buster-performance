#!/usr/bin/env bash
# usage: fixcmp.sh BIN_A BIN_B OUT : objects of sqlite3.c, shell.c, Lua, c-testsuite and musl's 1,336 units from two
# production drivers, one process per unit; lists the units whose objects differ
set -uo pipefail
a="$1"; b="$2"; out="$3"
W=$HOME/buster-fast-bench/wf-4961-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
L=$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src
CT=$HOME/buster-fast-bench/wf-c-testsuite/tests/single-exec
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
rm -rf "$out"; mkdir -p "$out/a" "$out/b"
cmpset() {
  local name="$1"; shift; local flags="$1"; shift
  local same=0 diff=0 list=""
  for f in "$@"; do
    local o; o=$(basename "$f" .c).o
    (cd "$out/a" && "$a" -c $flags "$f" -o "$o" 2>/dev/null) || echo "A failed $f"
    (cd "$out/b" && "$b" -c $flags "$f" -o "$o" 2>/dev/null) || echo "B failed $f"
    if cmp -s "$out/a/$o" "$out/b/$o"; then same=$((same+1)); else diff=$((diff+1)); list="$list $f"; fi
  done
  echo "$name: $diff of $((same+diff)) objects differ"
  for f in $list; do echo "  $f"; done
}
cmpset sqlite "-w -I$C/sqlite" $C/sqlite/sqlite3.c $C/sqlite/shell.c
cmpset lua "-w -DLUA_COMPAT_5_3 -DLUA_USE_LINUX" $(ls $L/*.c)
cmpset ctest "-w" $(ls $CT/*.c)
cmpset musl "$MF" $(cat $W/musl.files)
