#!/bin/bash
# user profiles of old and h3 on one lane, then --time on 1 and default lanes
D=$HOME/buster-fast-bench/5955-claude; cd $D; mkdir -p results/perf3
for i in buster_self raddbg; do mkdir -p /dev/shm/5955-claude/$i
 n=10; [ $i = raddbg ] && n=200; [ $i = hello_static ] && n=300
 for b in old head; do IFS=$'\t' read -r -a f < <(grep -P "^${b}_1t\t" lists/$i.h9.list)
  printf 'for i in $(seq %d); do %s > /dev/null 2>&1; done\n' $n "$(printf '%q ' "${f[@]:3}")" > /dev/shm/5955-claude/loop.sh
  taskset -c 2 perf record -q -F 5000 -e cycles:u -o /dev/shm/5955-claude/p.data bash /dev/shm/5955-claude/loop.sh 2>/dev/null
  perf report -i /dev/shm/5955-claude/p.data --comm ${b}1 --no-children --stdio -g none -n --percent-limit 0.5 2>/dev/null > results/perf3/$i.$b.txt; done
 for m in 1t mt; do for r in 1 2 3 4 5 6; do for b in old base head; do IFS=$'\t' read -r -a f < <(grep -P "^${b}_$m\t" lists/$i.h9.list); p=(); [ $m = 1t ] && p=(taskset -c 2)
  "${p[@]}" "${f[@]:3}" --time >> results/perf3/$i.$m.$b.time 2>&1; done; done; done; rm -rf /dev/shm/5955-claude/$i; done
