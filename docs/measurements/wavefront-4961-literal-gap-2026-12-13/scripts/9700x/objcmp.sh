#!/usr/bin/env bash
# usage: objcmp.sh CC_A CC_B OUT  -- compiles sqlite3.c, shell.c (plain, sys0, cli14), Lua's units, RAD's raddbg_main.c
# and musl's 1,336 units with both drivers, one unit per process, and lists the objects that differ
set -uo pipefail
A="$1"; B="$2"; out="$3"; W=$HOME/buster-fast-bench/4961-erff-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
LUA=$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src
RAD=$HOME/buster-fast-bench/wf-vs-tape-agy/rad/raddebugger-tape-5b0d5f6
rm -rf "$out"; mkdir -p "$out/a" "$out/b"
cmpone() { if cmp -s "$out/a/$1" "$out/b/$1"; then echo "same $1"; else echo "DIFF $1"; fi; }
for who in a b; do
  cc=$A; [ $who = b ] && cc=$B
  d="$out/$who"
  $cc -w -c -I$C/sqlite $C/sqlite/sqlite3.c -o $d/sqlite3.o
  $cc -w -c -I$C/sqlite $C/sqlite/shell.c -o $d/shell.o
  $cc -w -c -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION $C/sqlite/sqlite3.c -o $d/sqlite3-sys0.o
  $cc -w -c -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION $C/sqlite/shell.c -o $d/shell-sys0.o
  X="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_FTS5 -DSQLITE_ENABLE_GEOPOLY -DSQLITE_ENABLE_MATH_FUNCTIONS -DSQLITE_ENABLE_DBPAGE_VTAB -DSQLITE_ENABLE_DBSTAT_VTAB -DSQLITE_ENABLE_BYTECODE_VTAB -DSQLITE_ENABLE_OFFSET_SQL_FUNC -DSQLITE_ENABLE_STMTVTAB -DSQLITE_ENABLE_EXPLAIN_COMMENTS -DSQLITE_ENABLE_UNKNOWN_SQL_FUNCTION -DSQLITE_ENABLE_RTREE"
  $cc -w -c -I$C/sqlite $X $C/sqlite/sqlite3.c -o $d/sqlite3-cli14.o
  $cc -w -c -I$C/sqlite $X $C/sqlite/shell.c -o $d/shell-cli14.o
  mkdir -p $d/lua; for f in $(ls $LUA/*.c | grep -v '/luac.c$'); do $cc -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $f -o $d/lua/$(basename $f .c).o; done
  (cd $RAD/raddebugger/build && $cc -c -w -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/raddbg/raddbg_main.c -o $d/raddbg_main.o) || echo "rad failed $who"
  mkdir -p $d/musl; (cd $d/musl && for f in $(cat $W/musl.files); do $cc -c -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include $f; done)
done
for o in sqlite3.o shell.o sqlite3-sys0.o shell-sys0.o sqlite3-cli14.o shell-cli14.o raddbg_main.o; do cmpone $o; done
n=0; for f in $out/a/lua/*.o; do b=lua/$(basename $f); if ! cmp -s $f $out/b/$b; then echo "DIFF $b"; n=$((n+1)); fi; done; echo "lua: $n of $(ls $out/a/lua/*.o | wc -l) differ"
n=0; for f in $out/a/musl/*.o; do b=musl/$(basename $f); if ! cmp -s $f $out/b/$b; then echo "DIFF $b"; n=$((n+1)); fi; done; echo "musl: $n of $(ls $out/a/musl/*.o | wc -l) differ"
