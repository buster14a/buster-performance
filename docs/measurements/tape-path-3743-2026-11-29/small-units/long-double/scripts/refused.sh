#!/bin/bash
# refused.sh: the musl units the tape path leaves (the last small10's names) compiled three ways by this build
# (../tree-main): with --tape (the path's attempt, then the direct path's, then the full pipeline), by the default
# (the direct path's attempt, then the full pipeline) and with --no-direct (the full pipeline alone); three runs each,
# twice in turn. What an attempt that fails costs is the difference of two rows. A process a unit on CPU 2. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
E=task-clock,cycles:u,instructions:u,cycles:k,page-faults
T=/tmp/3743-refused
(cd ../tree-main && git log --oneline -1 && git status --short | head -12)
awk 'NR==FNR { taken[$0] = 1; next } { if (!taken[$NF]) print }' lists/musl-taken3.names lists/musl.new-tape > lists/musl-left.tape
awk 'NR==FNR { taken[$0] = 1; next } { if (!taken[$NF]) print }' lists/musl-taken3.names lists/musl.new-direct > lists/musl-left.direct
sed 's|/build/compiler -std=c99 |/build/compiler --no-direct -std=c99 |' lists/musl-left.direct > lists/musl-left.full
wc -l lists/musl-left.tape lists/musl-left.direct lists/musl-left.full | head -3; grep -c -- "--no-direct" lists/musl-left.full
one() { rm -rf $T && mkdir -p $T; echo "== $1"; taskset -c 2 perf stat -r 3 -e $E --pre "rm -rf $T/o; mkdir -p $T/o" -- bin/runlist -C $T/o -s $T/status lists/musl-left.$1 2>&1 > /dev/null | grep -E "cycles|faults|elapsed" | sed 's/ *#.*//' | cut -c1-80; echo "   written by: $(for f in $T/o/*.o; do readelf -p .comment $f 2>/dev/null | grep -o 'buster[a-z ]*' | head -1; done | sort | uniq -c | tr '\n' ' ')"; }
tail -1 /proc/buddyinfo
for round in 1 2; do for k in tape direct full; do one $k; done; done
tail -1 /proc/buddyinfo
rm -rf $T
