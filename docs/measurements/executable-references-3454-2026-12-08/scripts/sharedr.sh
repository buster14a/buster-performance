#!/bin/bash
# sharedr.sh OUT NAME...: benchmark-executable --only shared by compiler-NAME under perf stat (3 turns, the names'
# order turning), then a record of branch-misses:u each: where the mispredicted branches are.
cd ~/buster-fast-bench/3453-claude-epic/rf || exit 1
D=$PWD
out=$D/$1; shift
names=("$@"); n=${#names[@]}
export EXCLUSIVE_OWNER=claude-epic-3454 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
mkdir -p "$out"; rm -f "$out/done"
work=/dev/shm/claude-epic-3454-sh
for ((r = 0; r < 3; r++)); do
    for ((k = 0; k < n; k++)); do
        v=${names[$(((k + r) % n))]}
        mkdir -p "$work"
        ~/buster-fast-bench/exclusive.sh timeout -k 5 300 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 perf stat -e cycles:u,instructions:u,branches:u,branch-misses:u -o "$out/$v-$r.stat" "$D/compiler-$v" benchmark-executable --only shared --directory "$work" > "$out/$v-$r.txt" 2>&1
        rm -rf /dev/shm/claude-epic-3454-sh
    done
done
for v in "${names[@]}"; do
    mkdir -p "$work"
    ~/buster-fast-bench/exclusive.sh timeout -k 5 300 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 perf record -q -e branch-misses:u -c 211 -o "$out/$v.data" "$D/compiler-$v" benchmark-executable --only shared --directory "$work" > /dev/null 2>&1
    rm -rf /dev/shm/claude-epic-3454-sh
    nice perf script -i "$out/$v.data" -F ip,sym 2>/dev/null | awk '{print $1, $2}' | sort | uniq -c | sort -rn | head -200 > "$out/$v.ips"
    rm -f "$out/$v.data"
done
echo done > "$out/done"
