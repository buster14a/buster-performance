#!/usr/bin/env bash
# eng2 (main 962a5c53f with the inert runs, refused plans skipped and plans used where the engine reads a list) on
# the X-list units against eng10 (the inert runs alone): counters over 40 runs.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../eng2 962a5c53f >/dev/null 2>&1
git -C eng2 apply "$PWD"/eng2-src.patch && git -C eng2 diff --stat | tail -1
./bp-build.sh eng2; tail -1 build-eng2.log
cd xlist
for f in xl-none xl-plain xl-paste xl-str xlist; do
    for c in eng10 eng2; do
        ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -r 40 -e cycles:u,instructions:u,branch-misses:u -o perf-$c-$f.txt ../$c/build/compiler --tape -c -w -O0 $f.c -o /dev/shm/3743-xl-$c.o
        echo "$c $f $(grep -E 'cycles:u|instructions:u|branch-misses' perf-$c-$f.txt | cut -d, -f1 | tr '\n' ' ')"
    done
    cmp /dev/shm/3743-xl-eng10.o /dev/shm/3743-xl-eng2.o && echo "$f objects SAME"
done
rm -f /dev/shm/3743-xl-*.o
echo done
} > measure-xl3.log 2>&1
