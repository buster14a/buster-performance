#!/bin/bash
# perfann.sh FLAG COMPILER...: the hottest instructions of foreign_parse in the small input's links (FLAG: --scalar or
# an empty string for the default path).
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
flag=$1; shift
for c in "$@"; do
    rm -f perf-$c.data
    perf record -q -o perf-$c.data -e cycles:u -c 5000 -- bash -c "for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do taskset -c 2-9 ./compiler-$c link-foreign $flag --lanes 1 \$(cat inputs/small.args) > /dev/null 2>&1; done" > /dev/null 2>&1
    echo "== $c $flag"
    perf annotate -i perf-$c.data -s foreign_parse --stdio 2>/dev/null | grep -E "^ +[0-9]+\.[0-9]+ +:" | sort -rn | head -45
    rm -f perf-$c.data
done
