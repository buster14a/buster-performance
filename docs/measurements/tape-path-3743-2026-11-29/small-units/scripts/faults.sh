#!/bin/bash
# faults.sh [FLAGS...]: the page faults of one compile of an empty unit by this branch's build: by the function that
# took them and by 2 MB of address, and the anonymous ones' addresses in order. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
NEW=$W/../tree-main/build/compiler
(cd ../tree-main && git log --oneline -1)
T=/tmp/3743-faults; rm -rf $T; mkdir -p $T; cd $T; : > empty.c
for mode in "--tape" ""; do
  echo "== faults by the function that took them, '$mode'"
  perf record -q -e page-faults -c 1 -d -o /dev/shm/3743-faults.data -- taskset -c 2 $NEW $mode "$@" -c empty.c -o e.o > /dev/null 2>&1
  perf script -i /dev/shm/3743-faults.data -F comm,ip,sym,addr 2>/dev/null | grep "^ *compiler" > faults-raw.txt
  wc -l < faults-raw.txt
  awk '{ a = $2; s = $4; r = substr(a, 1, length(a) - 5); n[s] += 1; reg[s " " r] += 1 } END { for (s in n) { line = sprintf("%5d %s:", n[s], s); for (k in reg) { split(k, p, " "); if (p[1] == s) line = line sprintf(" %sxxxxx(%d)", p[2], reg[k]) } print line } }' faults-raw.txt | sort -rn | head -40 | cut -c1-230
done
cd /; rm -rf $T /dev/shm/3743-faults.data
