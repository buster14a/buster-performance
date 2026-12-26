#!/bin/bash
# evp.sh ROUNDS NAME PAD_A PAD_B: Lua's 33 files, cycles:u by function for one driver at two placements, K a run
export LC_ALL=C; I=$(realpath ../claude-6460-sweep-4f58a2868c47d713/wavefront-inputs); W=$(mktemp -d /dev/shm/6460.XXXX); mkdir $W/o; cp pads/$2-$3 $W/drvA; cp pads/$2-$4 $W/drvB; n=$1; f="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls $I/lua/src/*.c | grep -v luac.c | tr '\n' ' ')"; cd $W/o
for r in 1 2 3; do for a in A B; do perf record -q -e cycles:u -c 20011 -o $W/p -- taskset -c 2 bash -c "for ((i = 0; i < $n; i += 1)); do $W/drv$a -O2 $f; done" 2>/dev/null
perf report -q -i $W/p --sort comm,symbol --stdio -F sample,comm,sym 2>/dev/null | awk -v a=$a -v n=$n '$1+0>0 && $2 ~ /^drv/{s[$4]+=$1} END{for(k in s) printf "%s %s %.2f\n", a, k, s[k]*20011/n/1e3}'; done; done; rm -rf $W
