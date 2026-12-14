#!/bin/bash
# prof.sh VARIANT NAME ARGS...: perf record of benchmark-unwind --writer ARGS by compiler-VARIANT on CPU 2, and its
# report and annotation, under the lock.
cd ~/buster-fast-bench/3454-unwind-claude-fable || exit 1
v=$1; name=$2; shift 2
export EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE='unwind writer' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
mkdir -p prof
~/buster-fast-bench/exclusive.sh bash -c "perf record -q -e cycles:u -c 20011 -o prof/$name.data taskset -c 2 ./compiler-$v benchmark-unwind --writer $* > prof/$name.out 2>&1; perf report -i prof/$name.data --stdio --no-children 2>/dev/null | grep -v '^#' | grep -v '^\$' | head -25 > prof/$name.report; perf annotate -i prof/$name.data --stdio -l 2>/dev/null > prof/$name.annotate"
echo done > prof/$name.status
