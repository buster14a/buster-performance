#!/usr/bin/env bash
# zt1 with debug information (zt1g): Zydis's amalgamation alone by symbol and by source line, 40 compiles in one
# recording at a period of 100,003 cycles. After measure-zyd4.sh.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-zyd4.log 2>/dev/null; do sleep 20; done
git -C repo worktree add --detach ../zt1g 962a5c53f >/dev/null 2>&1
git -C zt1g apply "$PWD"/zyd/zyd1-src.patch && git -C zt1g diff --stat | tail -1
( cd zt1g && ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=1 ./build.sh --config Release > ../build-zt1g.log 2>&1; echo "build exit $?" )
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
compiler=$PWD/zt1g/build/compiler
mkdir -p zyd5
printf '%q ' "$compiler" "${rad_flags[@]}" "../src/zydis_only.c" -o /dev/shm/3743-claude-rad-zyd.o > /dev/shm/3743-claude-rad-zyd.cmd
( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -c 100003 -o /dev/shm/3743-claude-rad-zyd.data -- bash -c 'for i in $(seq 1 40); do eval "$(cat /dev/shm/3743-claude-rad-zyd.cmd)"; done' )
perf report -i /dev/shm/3743-claude-rad-zyd.data --no-children --comm compiler --sort sym -q --stdio 2>/dev/null | head -40 > zyd5/symbols.txt
for sym in tape_cc_refill front_plan_use_plain front_segment front_engine front_substitute front_engine_name; do
    perf report -i /dev/shm/3743-claude-rad-zyd.data --no-children --comm compiler --symbols "$sym" --sort srcline -q --stdio 2>/dev/null | head -70 > "zyd5/$sym.txt"
done
perf annotate -i /dev/shm/3743-claude-rad-zyd.data --stdio -s tape_cc_refill 2>/dev/null | head -400 > zyd5/tape_cc_refill.annotate.txt
rm -f /dev/shm/3743-claude-rad-zyd.data /dev/shm/3743-claude-rad-zyd.o /dev/shm/3743-claude-rad-zyd.cmd
echo done
} > measure-zyd5.log 2>&1
