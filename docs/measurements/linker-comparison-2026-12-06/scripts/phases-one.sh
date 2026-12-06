#!/bin/bash
# One hold: each linker's own phase report for one input, once with its threads and once on one thread (CPU 2).
D=$HOME/buster-fast-bench/linkers-claude
cd $D
input=$1
mkdir -p results/phases /dev/shm/linkers-claude/$input
for mode in mt 1t; do
    while IFS= read -r line; do
        [ -z "$line" ] && continue
        IFS=$'\t' read -r -a f <<< "$line"
        name=${f[0]}
        args=("${f[@]:3}")
        args=("${args[@]//\{AB\}/a}")
        case $name in
            buster*) flag=--time ;;
            mold*) flag=--perf ;;
            wild*) flag=--time ;;
            bald|bald_1t) flag=--perf ;;
            *) continue ;;
        esac
        case $name in
            mold*|wild*|bald*) args=("${args[0]}" --no-fork "${args[@]:1}") ;;
        esac
        "${args[@]}" > /dev/null 2>&1
        if [ "${f[1]}" = all ]; then
            "${args[0]}" "${args[@]:1}" $flag > results/phases/$input.$name.txt 2>&1
        else
            taskset -c "${f[1]}" "${args[0]}" "${args[@]:1}" $flag > results/phases/$input.$name.txt 2>&1
        fi
        echo "exit $?" >> results/phases/$input.$name.txt
    done < scripts/lists/$input.$mode.list
done
rm -rf /dev/shm/linkers-claude/$input
