#!/bin/bash
# empty.sh: where a process spends an empty unit: user cycles by function (2,000 processes) for this branch's tape
# path and direct path, and the kernel's by symbol (inclusive) for the tape path. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
NEW=$W/../tree-main/build/compiler
(cd ../tree-main && git log --oneline -1)
T=/tmp/3743-empty; rm -rf $T; mkdir -p $T; cd $T; : > empty.c
for mode in "--tape" ""; do
  echo "== an empty unit, '$mode': user cycles by function"
  perf record -q -e cycles:u -c 5003 -o /dev/shm/3743-empty.data -- bash -c "for i in \$(seq 2000); do taskset -c 2 $NEW $mode -c empty.c -o e.o; done" > /dev/null 2>&1
  perf report -i /dev/shm/3743-empty.data --no-children --percent-limit 1.0 --stdio --sort dso,symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | grep -v "bash\|libc.so\|ld-linux\|taskset" | head -45
done
echo "== an empty unit, --tape: the kernel's cycles, inclusive"
perf record -q -g -e cycles:k -c 5003 -o /dev/shm/3743-empty.data -- bash -c "for i in \$(seq 1500); do taskset -c 2 $NEW --tape -c empty.c -o e.o; done" > /dev/null 2>&1
perf report -i /dev/shm/3743-empty.data --children --percent-limit 2.0 --stdio --sort symbol -g none --comm compiler 2>/dev/null | grep -v "^#" | grep -v "^$" | head -70
echo "== page faults of one process by 2 MB of address (tape)"
perf record -q -e page-faults -c 1 -d -o /dev/shm/3743-empty.data -- taskset -c 2 $NEW --tape -c empty.c -o e.o > /dev/null 2>&1
perf script -i /dev/shm/3743-empty.data -F comm,addr,sym 2>/dev/null | grep "^ *compiler" | awk '{ a = strtonum("0x" $2); r = int(a / 2097152); n[r] += 1; s[r " " $3] += 1 } END { for (r in n) { printf "%6d faults at %x..:", n[r], r * 2097152; best = ""; for (k in s) { split(k, p, " "); if (p[1] == r && s[k] > n[r] / 6) best = best " " p[2] "(" s[k] ")" } print best } }' | sort -rn | head -40
cd /; rm -rf $T /dev/shm/3743-empty.data
