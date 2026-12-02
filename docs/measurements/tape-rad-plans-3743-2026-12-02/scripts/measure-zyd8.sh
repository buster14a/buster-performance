#!/usr/bin/env bash
# nm_macro.c's plan path by instruction: zt1g, 40 compiles at a period of 100,003 cycles, tape_cc_refill annotated.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-zyd7.log 2>/dev/null; do sleep 20; done
mkdir -p zyd8
~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -c 100003 -o /dev/shm/3743-zyd8.data -- bash -c 'for i in $(seq 1 40); do ./zt1g/build/compiler --tape -c zyd/nm_macro.c -o /dev/shm/3743-zyd8.o; done'
perf report -i /dev/shm/3743-zyd8.data --no-children --comm compiler --sort sym -q --stdio -n 2>/dev/null | head -20 > zyd8/symbols.txt
perf report -i /dev/shm/3743-zyd8.data --no-children --comm compiler --symbols tape_cc_refill --sort srcline -q --stdio 2>/dev/null | head -70 > zyd8/refill-lines.txt
perf annotate -i /dev/shm/3743-zyd8.data --stdio -s tape_cc_refill --no-source 2>/dev/null > zyd8/refill-annotate.txt
rm -f /dev/shm/3743-zyd8.data /dev/shm/3743-zyd8.o
echo done
} > measure-zyd8.log 2>&1
