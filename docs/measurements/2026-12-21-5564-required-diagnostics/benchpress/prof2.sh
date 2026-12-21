#!/bin/bash
u="-Iin/lua in/lua/lvm.c"
for a in base head2; do
  rm -f p2-$a.data
  taskset -c 2 perf record -q -e instructions:u -c 997 -o p2-$a.data -- bash -c "for i in \$(seq 100); do ./cc-$a -c $u -o /dev/shm/5564/p.o; done" >/dev/null 2>&1
  perf report -i p2-$a.data --no-children --sort symbol --stdio -q -n --comm cc-$a 2>/dev/null | awk "{print \$2, \$4}" > n-$a.txt
done
join -1 2 -2 2 -a1 -a2 -e 0 -o 0,1.1,2.1 <(sort -k2 n-base.txt) <(sort -k2 n-head2.txt) | awk "{d=\$3-\$2; if (d>150||d<-150) print d, \$2, \$3, \$1}" | sort -n | tail -25
echo; join -1 2 -2 2 -a1 -a2 -e 0 -o 0,1.1,2.1 <(sort -k2 n-base.txt) <(sort -k2 n-head2.txt) | awk "{d=\$3-\$2; if (d>150||d<-150) print d, \$2, \$3, \$1}" | sort -n | head -10
