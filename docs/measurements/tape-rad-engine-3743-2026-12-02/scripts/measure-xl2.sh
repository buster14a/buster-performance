#!/usr/bin/env bash
# The X-list variants (a paste, plain arguments, a stringification, none) by #3947's tree (dname0) and with the
# engine's inert runs (eng10): counters over 40 runs, and a per-symbol profile of the stringifying and pasting ones.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../eng10 962a5c53f >/dev/null 2>&1
git -C eng10 apply "$PWD"/eng1-src.patch && git -C eng10 diff --stat | tail -1
./bp-build.sh eng10; tail -1 build-eng10.log
cd xlist
for c in dname0 eng10; do
    for f in xl-none xl-plain xl-paste xl-str xlist; do
        ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -r 40 -e cycles:u,instructions:u,branch-misses:u -o perf-$c-$f.txt ../$c/build/compiler --tape -c -w -O0 $f.c -o /dev/shm/3743-xl.o
        echo "$c $f $(grep -E 'cycles:u|instructions:u|branch-misses' perf-$c-$f.txt | cut -d, -f1 | tr '\n' ' ')"
    done
done
for f in xl-paste xl-str; do
    ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -c 20011 -o /dev/shm/3743-xl.data -- bash -c "for i in \$(seq 1 30); do ../dname0/build/compiler --tape -c -w -O0 $f.c -o /dev/shm/3743-xl.o; done"
    perf report -i /dev/shm/3743-xl.data --no-children --comm compiler --sort sym -q --stdio 2>/dev/null | head -25 > report-$f.txt
    rm -f /dev/shm/3743-xl.data
done
echo done
} > ../measure-xl2.log 2>&1
