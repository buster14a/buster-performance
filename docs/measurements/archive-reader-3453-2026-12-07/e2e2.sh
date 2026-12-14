#!/bin/bash
# e2e2.sh: benchmark-import whole at the four placements of import_benchmark.c, main and the change (an3: the same
# import.c as the head) taking turns, two rounds, a hold of the lock a run.
cd ~/buster-fast-bench/3453-index-claude-fable/arch || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE="whole-archive reader" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
mkdir -p e2e2; rm -f e2e2.status
for round in 1 2; do
    for s in 64 448 1024 2560; do
        for c in am an3; do
            (cd ../tree-$c && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 taskset -c 2 ../compiler-${c}s$s benchmark-import --archive /usr/lib/libc.a) > e2e2/$c-s$s-$round.log 2>&1
            echo "$c $s $round $?" >> e2e2.status
        done
    done
done
echo done >> e2e2.status
