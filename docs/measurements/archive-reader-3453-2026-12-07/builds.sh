#!/bin/bash
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
for spec in 'am arch/arch-bench.patch' 'as arch/arch-bench-scalar.patch' 'an arch/arch-new.patch'; do
    set -- $spec
    rm -rf tree-$1 mk-$1.status
    ./mk4.sh $1 f384341daddea27f2f248d922ac77faa8494eadf $2
done
echo done > arch/builds.status
