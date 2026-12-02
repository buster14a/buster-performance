#!/usr/bin/env bash
# The front's cycles by source line on raddbg_main.c and Zydis alone: lcg (#3953's tree with debug information),
# 20 compiles (60 of Zydis) in one recording at a period of 100,003 cycles. Each step locks alone.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
compiler=$PWD/lcg/build/compiler
for unit in raddbg/raddbg_main zydis_only; do
    name=$(basename $unit)
    runs=20; if [[ $name == zydis_only ]]; then runs=60; fi
    mkdir -p srcline2/$name
    printf '%q ' "$compiler" "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-claude-rad-src.o > /dev/shm/3743-claude-rad-src.cmd
    ( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -c 100003 -o /dev/shm/3743-claude-rad-src.data -- bash -c "for i in \$(seq 1 $runs); do eval \"\$(cat /dev/shm/3743-claude-rad-src.cmd)\"; done" )
    perf report -i /dev/shm/3743-claude-rad-src.data --no-children --comm compiler --sort sym -q --stdio 2>/dev/null | head -50 > srcline2/$name/symbols.txt
    for sym in tape_cc_refill front_engine front_substitute front_segment __memmove_avx512_unaligned_erms front_raw_token tape_idents_grow front_plan_use_plain; do
        perf report -i /dev/shm/3743-claude-rad-src.data --no-children --comm compiler --symbols "$sym" --sort srcline -q --stdio 2>/dev/null | head -80 > "srcline2/$name/$sym.txt"
    done
    rm -f /dev/shm/3743-claude-rad-src.data /dev/shm/3743-claude-rad-src.o /dev/shm/3743-claude-rad-src.cmd
done
echo done
} > measure-srcline3.log 2>&1
