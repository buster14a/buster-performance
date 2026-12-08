#!/usr/bin/env bash
# measure.sh NAME DIR ARGS... : warmups, then PAIRS alternating base/head compiles pinned to CPU 2, perf counts each.
set -uo pipefail
name=$1; dir=$2; shift 2
D=~/buster-fast-bench/4406-claude
{ echo "== $name before"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; } >> $D/context.log
cd "$dir"
for w in 1 2; do for t in base head; do taskset -c 2 $D/bin-$t "$@" -o $D/obj/$name-$t.o > /dev/null 2>&1; done; done
for i in $(seq 1 $PAIRS); do
    order="base head"; [ $((i % 2)) = 0 ] && order="head base"
    for t in $order; do
        perf stat -x, -e task-clock,cycles,instructions -o $D/obj/perf.txt -- taskset -c 2 $D/bin-$t "$@" -o $D/obj/$name-$t.o > /dev/null 2>&1
        st=$?
        tc=$(awk -F, '$3=="task-clock"{print $1}' $D/obj/perf.txt); cy=$(awk -F, '$3=="cycles"{print $1}' $D/obj/perf.txt); ins=$(awk -F, '$3=="instructions"{print $1}' $D/obj/perf.txt)
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$name" "$t" "$i" "$st" "$tc" "$cy" "$ins" >> $D/results.tsv
    done
done
for t in base head; do printf '%s\t%s\t%s\n' "$name" "$t" "$(LC_ALL=C readelf -p .comment $D/obj/$name-$t.o | grep -o 'buster[a-z ]*$' | head -1)" >> $D/paths.tsv; done
cmp -s $D/obj/$name-base.o $D/obj/$name-head.o && echo "$name same-object" >> $D/paths.tsv || echo "$name objects-differ" >> $D/paths.tsv
{ echo "== $name after"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; } >> $D/context.log
