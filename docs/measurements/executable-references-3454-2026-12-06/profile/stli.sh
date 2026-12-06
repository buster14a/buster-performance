#!/bin/bash
# stli.sh OUT VARIANT...: store-to-load interlocks (a load that waits for an older store it can't forward from) of
# benchmark-executable --only shared --functions 180000 by each compiler-VARIANT on CPU 2: the count, and where
# in executable_resolve they are. Run under the lock.
cd ~/buster-fast-bench/3454-reference-claude-fable || exit 1
out=$1; shift
mkdir -p "$out"
work=/dev/shm/claude-fable-3454-reference
for v in "$@"; do
    rm -rf "$work"; mkdir -p "$work"
    perf stat -x, -e cycles:u,instructions:u,ls_bad_status2.stli_other:u,ls_stlf:u -o "$out/stli-$v.csv" taskset -c 2 ./compiler-$v benchmark-executable --only shared --functions 180000 --directory "$work" > "$out/stli-$v.txt" 2>&1
    rm -rf "$work"; mkdir -p "$work"
    perf record -q -e ls_bad_status2.stli_other:u -c 1009 -o "$out/$v.data" taskset -c 2 ./compiler-$v benchmark-executable --only shared --functions 180000 --directory "$work" > /dev/null 2>&1
    perf report -i "$out/$v.data" --stdio --no-children 2>/dev/null | grep -v '^#' | grep -v '^$' | head -12 > "$out/stli-$v.report"
    perf annotate -i "$out/$v.data" --stdio -l executable_resolve 2>/dev/null | grep -E "^\s+[0-9]+\.[0-9]+ :" | sort -rn | head -12 > "$out/stli-$v.annotate"
    rm -f "$out/$v.data"
done
rm -rf "$work"
echo done > "$out/done"
