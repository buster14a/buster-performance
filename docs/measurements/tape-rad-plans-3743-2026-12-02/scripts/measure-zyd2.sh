#!/usr/bin/env bash
# Zydis's amalgamation alone by source line: #3950's tree with debug information (eng8g; #3951 changes only the
# identifier table's growth), 40 compiles in one recording at a period of 100,003 cycles.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
compiler=$PWD/eng8g/build/compiler
mkdir -p zyd2
printf '%q ' "$compiler" "${rad_flags[@]}" "../src/zydis_only.c" -o /dev/shm/3743-claude-rad-zyd.o > /dev/shm/3743-claude-rad-zyd.cmd
( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -c 100003 -o /dev/shm/3743-claude-rad-zyd.data -- bash -c 'for i in $(seq 1 40); do eval "$(cat /dev/shm/3743-claude-rad-zyd.cmd)"; done' )
perf report -i /dev/shm/3743-claude-rad-zyd.data --no-children --comm compiler --sort sym -q --stdio 2>/dev/null | head -40 > zyd2/symbols.txt
for sym in tape_cc_refill front_plan_use_plain front_tape_reserve front_plan_refuses front_macro_planned front_segment front_engine front_substitute front_engine_name front_skip; do
    perf report -i /dev/shm/3743-claude-rad-zyd.data --no-children --comm compiler --symbols "$sym" --sort srcline -q --stdio 2>/dev/null | head -60 > "zyd2/$sym.txt"
done
rm -f /dev/shm/3743-claude-rad-zyd.data /dev/shm/3743-claude-rad-zyd.o /dev/shm/3743-claude-rad-zyd.cmd
echo done
} > measure-zyd2.log 2>&1
