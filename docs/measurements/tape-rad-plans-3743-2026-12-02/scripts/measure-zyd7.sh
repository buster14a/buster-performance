#!/usr/bin/env bash
# Where a plain plan's use spends its instructions: nm_macro.c (100,000 uses of NM(x)) and nm_plain.c (the same table
# written out) by zt1g, instructions and cycles by symbol. After measure-zyd6.sh.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-zyd6.log 2>/dev/null; do sleep 20; done
mkdir -p zyd7
for u in nm_macro nm_plain; do
    for ev in instructions:u cycles:u; do
        ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e $ev -c 20011 -o /dev/shm/3743-zyd7.data -- bash -c "for i in 1 2 3 4 5 6 7 8 9 10; do ./zt1g/build/compiler --tape -c zyd/$u.c -o /dev/shm/3743-zyd7.o; done"
        perf report -i /dev/shm/3743-zyd7.data --no-children --comm compiler --sort sym -q --stdio -n 2>/dev/null | head -30 > zyd7/$u-${ev%%:*}.txt
    done
done
rm -f /dev/shm/3743-zyd7.data /dev/shm/3743-zyd7.o
echo done
} > measure-zyd7.log 2>&1
