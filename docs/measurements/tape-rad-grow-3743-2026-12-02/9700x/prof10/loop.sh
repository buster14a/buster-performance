#!/usr/bin/env bash
kit=$1; unit=$2
source "$kit/options.sh"
cd "$kit/raddebugger/build"
for i in $(seq 1 20); do
    ~/buster-fast-bench/3743-claude-rad/eng8/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-prof10.o
done
