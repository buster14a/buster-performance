#!/bin/bash
# One hold: the C++ -g link by head-ab on one lane (CPU 2), --time's resolve and total, 6 links back to back and 6 with
# 200 ms between them, twice: whether a link that starts as the one before ends shares its CPU with that one's teardown.
D=$HOME/buster-fast-bench/4273-opencode
cd $D
mkdir -p results/backtoback /dev/shm/4273-opencode/synthcpp_g
line=$(grep -P "^headab_1t\t" lists/b/synthcpp_g.1t.list)
IFS=$'\t' read -r -a f <<< "$line"
args=("${f[@]:3}")
one() { taskset -c 2 "${args[@]}" --time 2>&1 | grep -E '^link-foreign|resolve' | tr '\n' ' ' | sed -E 's/ +/ /g' | cut -c1-90; echo; }
{
taskset -c 2 "${args[@]}" > /dev/null 2>&1
for round in 1 2; do
    sleep 0.3
    for i in 1 2 3 4 5 6; do echo -n "together $round $i "; one; done
    for i in 1 2 3 4 5 6; do sleep 0.2; echo -n "apart $round $i "; one; done
done
} > results/backtoback/synthcpp_g.txt 2>&1
rm -rf /dev/shm/4273-opencode/synthcpp_g
