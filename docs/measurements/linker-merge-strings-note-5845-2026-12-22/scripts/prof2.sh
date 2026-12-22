#!/bin/bash
# prof2.sh LIST A B: cycles (user and kernel) by symbol, 1200 links each in 6 alternating blocks of 200; also ips.
cd $HOME/buster-fast-bench/5845-claude; O=/dev/shm/5845-claude; mkdir -p $O results/prof; L=$1; shift
for b in "$@"; do IFS=$'\t' read -r -a f < <(grep "^$b	" lists/$L.list); printf '%q ' "${f[@]:3}" > $O/$b.sh; echo >> $O/$b.sh; done
for r in 1 2 3; do for b in "$@"; do perf record -q -c 100003 -e cycles -o $O/$b.$r -- taskset -c 2 bash -c "for i in {1..400}; do . $O/$b.sh; done" 2>/dev/null; done; done
for b in "$@"; do (for r in 1 2 3; do perf script -i $O/$b.$r --comm $b -F ip,sym 2>/dev/null; done | awk '{c[$1" "$2]+=1} END{for(i in c) print i, c[i]}' > results/prof/$b.ip2) & done; wait
rm -rf $O
