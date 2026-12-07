#!/bin/bash
# tw1.sh: builds the variants, then the many-small-objects link by each compiler and path, 5 rounds.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-2924 EXCLUSIVE_TITLE='link-foreign twins' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2924
./mk2.sh a rows.patch
./mk2.sh ab rows-patterns.patch
mkdir -p tw1
for round in 1 2 3 4 5; do
    for c in main a ab; do
        [ -x compiler-$c ] || continue
        ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-$c benchmark-foreign-gc --counts 16,512,4096 --only all --runs 41 --order no-gc-exact,no-gc-vector > tw1/$c-$round.txt 2>&1
    done
done
for c in main a ab; do
    [ -x compiler-$c ] || continue
    ~/buster-fast-bench/exclusive.sh perf stat -x, -e cycles:u,instructions:u,ls_bad_status2.stli_other:u,ls_misal_loads.ma64:u,L1-dcache-load-misses:u -o tw1/$c.stat taskset -c 2 ./compiler-$c benchmark-foreign-gc --counts 4096 --only all --runs 41 --order no-gc-vector > tw1/$c-stat.txt 2>&1
done
echo done > tw1/done
