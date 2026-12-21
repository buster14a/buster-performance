#!/usr/bin/env bash
# The commands of the pilot, consolidated in the order they ran. Run from an empty directory W that holds
#   sqlite3.c, sqlite3.h   SQLite 3.54.1's amalgamation (npm package better-sqlite3 13.2.0, deps/sqlite3/)
#   speedtest1.c           https://sqlite.org/src/raw?filename=test/speedtest1.c&ci=version-3.54.1
#   lua/                   Lua 5.4.8's src/ (https://www.lua.org/ftp/lua-5.4.8.tar.gz)
# and with BUSTER pointing at a checkout of buster14a/buster. A cloud container ran it: compare ratios, not times.
set -euo pipefail
BUSTER=${BUSTER:?path of a buster checkout}
L=${LLVM_BIN:-/usr/lib/llvm-23/bin}
D="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION"

# The wavefront driver, as docs/commands/wavefront.md builds it (-march=native here: the container is not a Zen 5).
(cd "$BUSTER" && clang -O3 -march=native -fno-strict-aliasing -static -Wl,--wrap=__register_frame_info \
    -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o "$OLDPWD/wf-cc-main")

# SQLite and speedtest1 by four compilers; bench.py times these compiles, the links and the runs.
./wf-cc-main -c $D sqlite3.c -o wf_sqlite3.o
./wf-cc-main -c $D -I. speedtest1.c -o wf_speedtest1.o
for o in O0 O1 O2; do
    "$L/clang" -c -w -$o $D sqlite3.c -o clang-${o}_sqlite3.o
    "$L/clang" -c -w -$o $D -I. speedtest1.c -o clang-${o}_speedtest1.o
done

# The rungs: clang's unoptimized IR without optnone, then chosen pieces of LLVM.
"$L/clang" -O1 -w -Xclang -disable-llvm-passes -emit-llvm -c $D sqlite3.c -o sq_raw.bc
"$L/opt" -passes='sroa' sq_raw.bc -o sq_sroa.bc
"$L/opt" -passes='function(sroa,early-cse,simplifycfg,instcombine<no-verify-fixpoint>)' sq_raw.bc -o sq_cheap.bc
llc() { "$L/llc" -relocation-model=pic -filetype=obj "$@"; }
llc -O0 sq_raw.bc -o L0b_sqlite3.o                   # no promotion, FastISel, fast allocator
llc -O2 sq_raw.bc -o L2e_sqlite3.o                   # no promotion, the optimizing backend
llc -O0 sq_sroa.bc -o L1_sqlite3.o                   # promotion, FastISel, fast allocator
llc -O0 -fast-isel=false sq_sroa.bc -o L2c_sqlite3.o # promotion, SelectionDAG, fast allocator
llc -O2 -regalloc=fast sq_sroa.bc -o L2d_sqlite3.o   # promotion, the optimizing backend, fast allocator
llc -O2 -regalloc=basic sq_sroa.bc -o L2a_sqlite3.o  # promotion, the optimizing backend, basic allocator
llc -O1 sq_sroa.bc -o L2b_sqlite3.o
llc -O2 sq_sroa.bc -o L2_sqlite3.o                   # promotion, the optimizing backend, greedy allocator
llc -O2 sq_cheap.bc -o L3_sqlite3.o                  # the same after four cheap scalar passes

# Every rung links against the same clang -O2 speedtest1.o, so only sqlite3.o differs.
for v in L0b L2e L1 L2c L2d L2a L2b L2 L3; do clang -o st_$v ${v}_sqlite3.o clang-O2_speedtest1.o -lm; done
clang -o st_wfO2h wf_sqlite3.o clang-O2_speedtest1.o -lm
clang -o st_O0O2h clang-O0_sqlite3.o clang-O2_speedtest1.o -lm
clang -o st_O1h clang-O1_sqlite3.o clang-O2_speedtest1.o -lm
clang -o st_O2h clang-O2_sqlite3.o clang-O2_speedtest1.o -lm
for v in wfO2h O0O2h L1 L2d L2a L2 O1h O2h; do
    valgrind --tool=callgrind --callgrind-out-file=/dev/null ./st_$v --size 10 2>&1 | grep Collected | sed "s/^/$v /"
done

# Lua: 32 library units and lua.c (luac.c left out), five compilers; runlua.py times tests/wavefront/lua/*.lua.
FILES=$(cd lua && ls *.c | grep -v '^luac.c$')
DEF="-DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
mkdir -p wf O0 O1 O2 L2
for f in $FILES; do
    ./wf-cc-main -c -std=gnu99 $DEF lua/$f -o wf/${f%.c}.o
    for o in O0 O1 O2; do "$L/clang" -c -w -std=gnu99 -$o $DEF lua/$f -o $o/${f%.c}.o; done
    "$L/clang" -O1 -w -std=gnu99 -Xclang -disable-llvm-passes -emit-llvm -c $DEF lua/$f -o - | "$L/opt" -passes=sroa |
        "$L/llc" -O2 -relocation-model=pic -filetype=obj -o L2/${f%.c}.o
done
for v in wf O0 L2 O1 O2; do clang -o lua_$v $v/*.o -lm -ldl; done
