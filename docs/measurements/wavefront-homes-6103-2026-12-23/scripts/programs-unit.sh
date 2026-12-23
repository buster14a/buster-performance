#!/bin/bash
# unit.sh ARM UNIT: one object. Arms: o0 (buster-wf-cc), opt-X (buster-wf-opt -O2 of tree X), cl2 (clang -O2)
S=${WORK:?a directory with the inputs, the builds and zen5.flags}; P=$S/prog; I=$S/wf-inputs; a=$1; u=$2; o=$P/obj/$a; mkdir -p $o; T=${TESTS:-${MAIN:?a checkout of main}/tests/wavefront}/opt_bench
SQ="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$I/corpus/sqlite"; x=--opt-strict
case $u in
  lua_*) f="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX -Dluai_makeseed(L)=0x5eedu"; s=$I/lua/src/${u#lua_}.c;;
  sqlite3) f=$SQ; s=$I/corpus/sqlite/sqlite3.c;;
  speedtest1) f=$SQ; s=$P/speedtest1.c;;
  al) f="-I$T"; s=$T/array_loops.c;;
  t2) f="-I$T"; s=$T/track2_plain.c;;
  radbin) cd $I/raddebugger/build; x=--opt-report; f="-mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags-only-I freetype2) -isystem $(clang -print-resource-dir)/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include"; s=../src/radbin/radbin_main.c;;
esac
case $a in
  o0) $P/bin/cc-main -w $f -c $s -o $o/$u.o;;
  opt-*) $P/bin/$a -w -O2 $x $f -c $s -o $o/$u.o 2> $o/$u.log;;
  cl2) clang -w -O2 $f -c $s -o $o/$u.o;;
esac && echo "ok $a $u" || { echo "FAIL $a $u"; head -3 $o/$u.log 2>/dev/null; }
