#!/bin/bash
# arms.sh ARM UNIT: one object. Units: lua_X, sqlite3, speedtest1, radbin, al (array_loops), t2 (track2_plain). x86-64 unless ARM ends in z (znver5).
S=${WORK:?the work directory}; R=${INPUTS:?directory with meas/in: SQLite, Lua, and main4: buster at 2f5b6515f}; a=$1; u=$2; o=$S/obj/$a; mkdir -p $o; I=$R/meas/in/sq/sqlite-amalgamation-3530200; L=$R/meas/in/lua/src; T=$R/main4/tests/wavefront/opt_bench
case $u in
  lua_*) f="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX"; s=$L/${u#lua_}.c;;
  sqlite3) f="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$I"; s=$I/sqlite3.c;;
  speedtest1) f="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$I"; s=$R/meas/in/speedtest1.c;;
  al) f="-I$T"; s=$T/array_loops.c;;
  t2) f="-I$T"; s=$T/track2_plain.c;;
  radbin) cd $R/ext/raddebugger/build 2>/dev/null || { mkdir -p $R/ext/raddebugger/build; cd $R/ext/raddebugger/build; }
    f="-mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags-only-I freetype2) -isystem $(clang -print-resource-dir)/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include"; s=../src/radbin/radbin_main.c;;
esac
m=; b=$a; case $a in *z) m=-march=znver5; b=${a%z};; esac
case $b in
  o0) $S/bin/wf-cc -w $m $f -c $s -o $o/$u.o;;
  opt) x=--opt-strict; [ $u = radbin ] && x=--opt-report; $S/bin/wf-opt -w -O2 $x $m $f -c $s -o $o/$u.o 2> $o/$u.log;;
  cl2) clang -w -O2 $m $f -c $s -o $o/$u.o;;
  cl3) clang -w -O3 $m $f -c $s -o $o/$u.o;;
  be|bei|bec) clang -w -O2 -Xclang -disable-llvm-passes -emit-llvm $m $f -c $s -o $o/$u.bc && /usr/lib/llvm-23/bin/opt -passes="$(cat $S/tool/$b.pipe)" $o/$u.bc -o $o/$u.p.bc && clang -w -O2 -Xclang -disable-llvm-passes $m -c $o/$u.p.bc -o $o/$u.o && rm -f $o/$u.bc $o/$u.p.bc;;
esac && echo "ok $a $u" || echo "FAIL $a $u"
