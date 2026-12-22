#!/bin/bash
cd $HOME/buster-fast-bench/5847-claude || exit 1
for input in self sqlite; do
    for v in zl zs; do
        taskset -c 2 bin/streams $input/$v inputs/$input/$v/*.o || exit 1
    done
done | tee results/streams.txt
