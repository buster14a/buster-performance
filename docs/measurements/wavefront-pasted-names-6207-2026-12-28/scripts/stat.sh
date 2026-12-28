#!/bin/bash
# prof.sh UNITS -- ARMS : instruction counts and samples by function; run it under exclusive.sh
T=~/buster-fast-bench/claude-6207-tmp; cd $T; W=~/buster-fast-bench/claude-6207-sweep-5c7e41818b0cff56/wavefront-inputs
units=(); while [ "$1" != -- ]; do units+=("$1"); shift; done; shift
RAD=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem $(clang -print-resource-dir)/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
for u in "${units[@]}"; do
case $u in
raddbg) d=$W/raddebugger/build; A=("${RAD[@]}" ../src/raddbg/raddbg_main.c);;
radbin) d=$W/raddebugger/build; A=("${RAD[@]}" ../src/radbin/radbin_main.c);;
lnk) d=$W/raddebugger/build; A=("${RAD[@]}" ../src/linker/lnk.c);;
sqlite3) d=$T; A=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$W/corpus/sqlite $W/corpus/sqlite/sqlite3.c);;
shell) d=$T; A=(-w -c -I$W/corpus/sqlite $W/corpus/sqlite/shell.c);;
lvm) d=$T; A=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $W/lua/src/lvm.c);;
ctest) d=$T; A=(-w -c $W/c-testsuite/tests/single-exec/00180.c);;
esac
cd $d || { echo "no $d"; continue; }
for a in "$@"; do
  if ! taskset -c 2 $T/$a/cc "${A[@]}" -o /dev/shm/p6207.o 2>/dev/shm/p6207.err; then echo "FAILED $u $a: $(head -2 /dev/shm/p6207.err)"; continue; fi
  for r in 1 2 3 4 5; do taskset -c 2 perf stat -x, -e instructions:u,cycles:u,cycles:k $T/$a/cc "${A[@]}" -o /dev/shm/p6207.o 2>&1 | awk -F, -v p="STAT $u $a" '{v[$3]=$1} END{print p, v["instructions:u"], v["cycles:u"], v["cycles:k"]}'; done
done; done; rm -f /dev/shm/p6207.*
