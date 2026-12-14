#!/bin/bash
# perfsym3.sh FLAG COMPILER...: cycles by function over 100 links of the small input, twice a compiler, alternating.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
flag=$1; shift
for turn in 1 2; do
    for c in "$@"; do
        rm -f perf-$c.data
        perf record -q -o perf-$c.data -e cycles -c 20000 -- bash -c "for i in \$(seq 100); do taskset -c 2-9 ./compiler-$c link-foreign $flag --lanes 1 \$(cat inputs/small.args) > /dev/null 2>&1; done" > /dev/null 2>&1
        echo "== $c $flag turn $turn"
        perf report -i perf-$c.data --comm compiler-$c --sort symbol -n --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | grep -v "\[k\]" | head -34
        echo "kernel $(perf report -i perf-$c.data --comm compiler-$c --sort symbol -n --stdio 2>/dev/null | grep "\[k\]" | awk '{s += $2} END {print s}')"
        rm -f perf-$c.data
    done
done
