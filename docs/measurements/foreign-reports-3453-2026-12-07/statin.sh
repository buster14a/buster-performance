#!/bin/bash
# stat.sh FLAG COMPILER...: user instructions, cycles and branch misses of a link of the small input, 15 runs each.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
flag=$1; shift
for c in "$@"; do
    echo "== $c $flag"
    perf stat -r 15 -e instructions:u,cycles:u,branches:u,branch-misses:u,L1-dcache-load-misses:u -- taskset -c 2-9 ./compiler-$c link-foreign $flag --lanes 1 $(cat inputs/$INPUT.args) 2>&1 > /dev/null | grep -E "instructions|cycles|branch|L1" | awk '{print $1, $2, $(NF-1), $NF}'
done
