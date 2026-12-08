#!/bin/bash
# profr.sh OUT NAME ROW...: perf records of benchmark-executable's one references row (BUSTER_TEST_REFERENCES_ROW,
# prof.patch's) by compiler-NAME, a hold of the lock a row; the samples' addresses and symbols as text.
cd ~/buster-fast-bench/3453-claude-epic/rf || exit 1
out=$1; name=$2; shift 2
export EXCLUSIVE_OWNER=claude-epic-3454 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
mkdir -p $out
for row in "$@"; do
    tag=$(echo $row | tr ':' '-')
    ~/buster-fast-bench/exclusive.sh timeout -k 5 120 env BUSTER_TEST_HOST_BUSY=0 BUSTER_TEST_REFERENCES_ROW=$row taskset -c 2 perf stat -e cycles:u,instructions:u,branch-misses:u,ls_bad_status2.stli_other:u -o $out/$name-$tag.stat ./compiler-$name benchmark-executable --only references > $out/$name-$tag.out 2>&1
    ~/buster-fast-bench/exclusive.sh timeout -k 5 120 env BUSTER_TEST_HOST_BUSY=0 BUSTER_TEST_REFERENCES_ROW=$row taskset -c 2 perf record -q -e cycles:u -c 50021 -o $out/$name-$tag.data ./compiler-$name benchmark-executable --only references > /dev/null 2>&1
    nice perf script -i $out/$name-$tag.data -F ip,sym 2>/dev/null | awk '{print $1, $2}' | sort | uniq -c | sort -rn > $out/$name-$tag.ips
    rm -f $out/$name-$tag.data
done
