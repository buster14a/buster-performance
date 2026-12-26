#!/bin/bash
# evr.sh ROUNDS CORPUS BASE HEAD: cycles:u and branch-misses:u by function, in K a run, over four placements an arm
export LC_ALL=C; I=$(realpath ../claude-6460-sweep-4f58a2868c47d713/wavefront-inputs); n=$1; c=$2; A=$3; B=$4; W=$(mktemp -d /dev/shm/6460.XXXX); P="${PADS:-0 528 1584 2640}"; mkdir $W/o $W/A $W/B; Q=$I/corpus/sqlite
rh="-isystem $(clang -print-resource-dir)/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include -I/usr/include/freetype2 -I/usr/include/libpng16"
rf="-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\\\"5b0d5f6\\\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $rh"
i=0; for p in $P; do cp pads3/$A-$p $W/A/drv$i; cp pads3/$B-$p $W/B/drv$i; i=$((i+1)); done; k=$i
case $c in raddbg) d=$I/raddebugger/build; f="$rf ../src/raddbg/raddbg_main.c -o $W/o/x.o";; lua33) d=$W/o; f="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls $I/lua/src/*.c | grep -v luac.c | tr '\n' ' ')";; sqlite3) d=$W/o; f="-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$Q $Q/sqlite3.c";; esac
cd $d; for e in cycles:${CP:-100003} branch-misses:${BP:-2003}; do x=${e%:*}; q=${e##*:}; for arm in A B; do
perf record -q -e $x:u -c $q -o $W/p -- taskset -c 2 bash -c "for ((i = 0; i < $n; i += 1)); do for d in $W/$arm/drv*; do \$d -O2 $f; done; done" 2>/dev/null
perf report -q -i $W/p --sort comm,symbol --stdio -F sample,comm,sym 2>/dev/null | awk -v a=$arm -v e=$x -v c=$q -v n=$((n*k)) '$1+0>0 && $2 ~ /^drv/{s[$4]+=$1} END{for(k in s) printf "%s %s %s %.2f\n", a, e, k, s[k]*c/n/1e3}'; done; done; rm -rf $W
