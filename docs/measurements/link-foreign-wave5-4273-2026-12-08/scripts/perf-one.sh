#!/bin/bash
# One hold: perf record of one buster configuration of a list (after a warm-up run), REPEAT runs, and its report by
# symbol. usage: perf-one.sh LISTS_DIR RESULTS_DIR LIST NAME REPEAT
D=$HOME/buster-fast-bench/4273-antigravity
cd $D
lists=$1; results=$2; list=$3; want=$4; repeat=$5
input=${list%.*}
mkdir -p $results /dev/shm/4273-antigravity/$input
while IFS= read -r line; do
    [ -z "$line" ] && continue
    IFS=$'\t' read -r -a f <<< "$line"
    name=${f[0]}
    [ "$name" = "$want" ] || continue
    args=("${f[@]:3}")
    pin=()
    [ "${f[1]}" != all ] && pin=(taskset -c "${f[1]}")
    "${pin[@]}" "${args[@]}" > /dev/null 2>&1
    rm -f $results/$list.$name.perf.data
    for i in $(seq $repeat); do
        "${pin[@]}" perf record -q -F 20000 -g -o $results/$list.$name.perf.data.$i "${args[@]}" > /dev/null 2>&1
    done
    perf report -i $results/$list.$name.perf.data.1 --no-children -g none --sort symbol --percent-limit 0.4 --stdio 2> /dev/null | grep -v '^$' > $results/$list.$name.symbols.txt
    perf report -i $results/$list.$name.perf.data.1 --no-children -g none --sort symbol,srcline --percent-limit 0.25 --stdio 2> /dev/null | grep -v '^$' > $results/$list.$name.lines.txt
done < $lists/$list.list
rm -f $results/$list.$want.perf.data*
rm -rf /dev/shm/4273-antigravity/$input
