#!/usr/bin/env bash
kit=$1; unit=$2; out=$3
source "$kit/options.sh"
( cd "$kit/raddebugger/build" && BUSTER_TEST_TAPE_BAILS=/dev/shm/3743-prof10.bails ~/buster-fast-bench/3743-claude-rad/eng8/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-prof10.o )
echo "bails: $(cat /dev/shm/3743-prof10.bails 2>/dev/null | head -c 200)"
rm -f /dev/shm/3743-prof10.bails
perf record -q -e cycles:u -c 20011 -o "$out" -- ~/buster-fast-bench/3743-claude-rad/prof10/loop.sh "$kit" "$unit" > /dev/null 2>&1
