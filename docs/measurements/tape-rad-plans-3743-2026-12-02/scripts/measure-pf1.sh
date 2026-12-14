#!/usr/bin/env bash
# Where RAD's units take their page faults: every fault recorded (zt2g, debug information), by symbol and by source
# line, for raddbg_main.c and metagen_main.c; and their kernel cycles by kernel symbol. After measure-zyd12.sh.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-zyd12.log 2>/dev/null; do sleep 20; done
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
mkdir -p pf1
for unit in raddbg/raddbg_main metagen/metagen_main; do
    name=$(basename $unit)
    printf '%q ' ~/buster-fast-bench/3743-claude-rad/zt2g/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-pf1.o > /dev/shm/3743-pf1.cmd
    ( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -e page-faults -c 1 -o /dev/shm/3743-pf1.data -- bash -c 'for i in 1 2 3 4 5; do eval "$(cat /dev/shm/3743-pf1.cmd)"; done' ) 2> pf1/$name-record.txt
    perf report -i /dev/shm/3743-pf1.data --no-children --comm compiler --sort sym -q --stdio -n 2>/dev/null | head -40 > pf1/$name-symbols.txt
    perf report -i /dev/shm/3743-pf1.data --no-children --comm compiler --sort srcline -q --stdio -n 2>/dev/null | head -60 > pf1/$name-lines.txt
    ( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -e cycles:k -c 20011 -o /dev/shm/3743-pf1k.data -- bash -c 'for i in 1 2 3 4 5; do eval "$(cat /dev/shm/3743-pf1.cmd)"; done' ) 2> pf1/$name-krecord.txt
    perf report -i /dev/shm/3743-pf1k.data --no-children --comm compiler --sort sym -q --stdio -n 2>/dev/null | head -40 > pf1/$name-kernel.txt
    rm -f /dev/shm/3743-pf1.data /dev/shm/3743-pf1k.data /dev/shm/3743-pf1.o
done
rm -f /dev/shm/3743-pf1.cmd
echo done
} > measure-pf1.log 2>&1
