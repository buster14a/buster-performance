#!/bin/bash
# e2e.sh: benchmark-import whole, main's build and the change's taking turns, three rounds, a hold of the lock a run.
cd ~/buster-fast-bench/3453-index-claude-fable/arch || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='whole-archive reader' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
until [ -f head.status ]; do sleep 5; done
mkdir -p e2e; rm -f e2e.status
for round in 1 2 3; do
    for c in am ah; do
        (cd ../tree-$c && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 taskset -c 2 ../compiler-$c benchmark-import --archive /usr/lib/libc.a) > e2e/$c-$round.log 2>&1
        echo "$c $round $?" >> e2e.status
    done
done
echo done >> e2e.status
