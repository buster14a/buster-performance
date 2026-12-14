#!/bin/bash
# asmw.sh NAME...: each compiler-NAME's executable_eh_frame_walk (the benchmark unit's copy, the last by address),
# disassembled into eh/walk-NAME.s.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
for c in "$@"; do
    a=$(nm -S compiler-$c | grep " t executable_eh_frame_walk" | sort | tail -1)
    start=0x$(echo $a | cut -d" " -f1); size=0x$(echo $a | cut -d" " -f2)
    objdump -d --no-show-raw-insn --start-address=$start --stop-address=$((start+size)) compiler-$c | tail -n +7 | cut -f2- > walk-$c.s
done
