#!/bin/bash
# One hold: link-foreign --time of every buster configuration of a list, each REPEAT times after a warm-up run.
# usage: phases.sh LISTS_DIR RESULTS_DIR LIST REPEAT
D=$HOME/buster-fast-bench/4273-antigravity
cd $D
lists=$1; results=$2; list=$3; repeat=$4
input=${list%.*}
mkdir -p $results /dev/shm/4273-antigravity/$input
while IFS= read -r line; do
    [ -z "$line" ] && continue
    IFS=$'\t' read -r -a f <<< "$line"
    name=${f[0]}
    args=("${f[@]:3}")
    case "${args[1]}" in link-foreign) ;; *) continue ;; esac
    pin=()
    [ "${f[1]}" != all ] && pin=(taskset -c "${f[1]}")
    "${pin[@]}" "${args[@]}" > /dev/null 2>&1
    : > $results/$list.$name.txt
    for i in $(seq $repeat); do
        "${pin[@]}" "${args[@]}" --time >> $results/$list.$name.txt 2>&1
        echo "exit $?" >> $results/$list.$name.txt
    done
done < $lists/$list.list
rm -rf /dev/shm/4273-antigravity/$input
