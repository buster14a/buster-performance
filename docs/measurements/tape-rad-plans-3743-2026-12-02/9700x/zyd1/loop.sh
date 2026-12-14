#!/usr/bin/env bash
kit=$1; cc=$2; unit=$3
source "$kit/options.sh"
cd "$kit/raddebugger/build"
for i in $(seq 1 20); do
    "$cc" "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-zyd1.o
done
