#!/bin/bash
# pfault.sh: one hold. Every page fault of hello_pie on one lane, its address and its code, pA and pB.
cd ~/buster-fast-bench/5848-claude || exit 2
i=hello_pie; mkdir -p pf /dev/shm/5848-claude/$i
line=$(sed "s#/dev/shm/5848-claude/$i/[^\t]*\.out#/dev/shm/5848-claude/$i/one.out#g" lists/$i.1t.list | head -1); IFS=$'\t' read -r -a f <<< "$line"
for b in pA pB; do real/$b "${f[@]:4}"; for r in 1 2 3 4 5; do perf record -q -e page-faults -c 1 -d -o pf/$b.$r.data -- taskset -c 2 real/$b "${f[@]:4}" > /dev/null 2>&1; perf script -i pf/$b.$r.data -F comm,ip,sym,addr 2>/dev/null | grep "^ *p[AB]" > pf/$b.$r.txt; done; done
rm -rf /dev/shm/5848-claude/$i
