#!/bin/sh
# perf stat of a -c of each input with each compiler, pinned to one core; checks the object came from the tape path.
cd "$(dirname "$0")"
for n in 1024 2048 4096; do
    for t in base change; do
        ./$t/build/compiler -c case$n.c -o $t-$n.o && printf "%s %s %s\n" $t $n "$(readelf -p .comment $t-$n.o | grep -o "buster.*")"
        taskset -c 3 perf stat -x, -r 30 -e task-clock,cycles,instructions ./$t/build/compiler -c case$n.c -o $t-$n.o 2>&1 | sed "s/^/$t $n /"
    done
done
