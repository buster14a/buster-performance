#!/usr/bin/env bash
kit=$1; cc=$2; unit=$3; out=$4
source "$kit/options.sh"
cd "$kit/raddebugger/build"
BUSTER_TEST_TAPE_BAILS=/dev/shm/3743-zyd1.bails "$cc" "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-zyd1.o
echo "$unit status $? bails: $(cat /dev/shm/3743-zyd1.bails 2>/dev/null | head -c 300)"
rm -f /dev/shm/3743-zyd1.bails
perf stat -r 10 -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults -x, -o "$out.stat" "$cc" "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-zyd1.o
cat "$out.stat"
