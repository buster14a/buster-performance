#!/bin/bash
# sim.sh [TAG]: the generator alone under valgrind (a build without AVX-512): its instructions, the simulated misses
# of a 32 KB 8-way instruction cache for the whole process, and its executed code's footprint in 64-byte lines.
cd "$(dirname "$0")"
tag=${1:-now}
clang -O3 -g -march=haswell -I/home/user/wt-gen/src -fwrapv -funsigned-char -fno-strict-aliasing -w gen_main_cg.c -o gen-cg || exit 1
valgrind --tool=cachegrind --cache-sim=yes --I1=32768,8,64 --D1=49152,12,64 --LL=1048576,16,64 --cachegrind-out-file=/tmp/claude-0/sim-i.out ./gen-cg sq-bench/sqlite3.i -o /dev/null 2>&1 | grep -E "I1 *misses" | awk '{printf "I1 misses %s; ", $NF}'
valgrind --tool=callgrind --dump-instr=yes --compress-pos=no --compress-strings=no --callgrind-out-file=/tmp/claude-0/sim-a.out ./gen-cg sq-bench/sqlite3.i -o /dev/null > /dev/null 2>&1
python3 footprint.py /tmp/claude-0/sim-a.out 2>/dev/null | head -7 | tr '\n' ';' | sed 's/ of instructions in / /g; s/distinct 64-byte lines executed/lines/'; echo " <- $tag"
