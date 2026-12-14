#!/bin/bash
# One hold: hardware counters of each one-thread configuration of a list, perf stat -r 5 pinned to CPU 2 (taskset
# outside perf stat), forking linkers told not to fork so that their work is counted.
D=$HOME/buster-fast-bench/linkers-claude
cd $D
list=$1
input=${list%.*}
mkdir -p results/perf /dev/shm/linkers-claude/$input
: > results/perf/$list.csv
while IFS= read -r line; do
    [ -z "$line" ] && continue
    IFS=$'\t' read -r -a f <<< "$line"
    name=${f[0]}
    args=("${f[@]:3}")
    args=("${args[@]//\{AB\}/a}")
    case $name in
        mold*|wild*|bald*) args=("${args[0]}" --no-fork "${args[@]:1}") ;;
    esac
    "${args[@]}" > /dev/null 2>&1
    taskset -c 2 perf stat -x, -r 5 -e task-clock,cycles,instructions,page-faults -o results/perf/$list.$name.txt -- "${args[@]}" > /dev/null 2>&1
    echo "$name exit $?" >> results/perf/$list.csv
    sed "s/^/$name,/" results/perf/$list.$name.txt | grep -v '^[^,]*,#' >> results/perf/$list.csv
done < scripts/lists/$list.list
rm -rf /dev/shm/linkers-claude/$input
