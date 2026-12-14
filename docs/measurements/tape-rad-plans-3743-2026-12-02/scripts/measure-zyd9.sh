#!/usr/bin/env bash
# Instructions by symbol, unthrottled (a period of 1,000,003, 40 compiles): nm_macro.c and nm_plain.c by zt1g.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-zyd8.log 2>/dev/null; do sleep 20; done
mkdir -p zyd9
for u in nm_macro nm_plain; do
    ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -e instructions:u -c 1000003 -o /dev/shm/3743-zyd9.data -- bash -c "for i in \$(seq 1 40); do ./zt1g/build/compiler --tape -c zyd/$u.c -o /dev/shm/3743-zyd9.o; done" 2> zyd9/$u-record.txt
    perf report -i /dev/shm/3743-zyd9.data --no-children --comm compiler --sort sym -q --stdio -n 2>/dev/null | head -25 > zyd9/$u.txt
    perf report -i /dev/shm/3743-zyd9.data --no-children --comm compiler --symbols tape_cc_refill --sort srcline -q --stdio -n 2>/dev/null | head -40 > zyd9/$u-refill.txt
done
rm -f /dev/shm/3743-zyd9.data /dev/shm/3743-zyd9.o
echo done
} > measure-zyd9.log 2>&1
