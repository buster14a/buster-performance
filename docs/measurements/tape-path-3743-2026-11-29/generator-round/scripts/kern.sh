#!/bin/bash
# kern.sh NAME: where the kernel spends a compile of sqlite3.c (cycles:k by kernel symbol over 200 processes), and
# the page faults of one compile by the address they are at (user data addresses, to 2 MB), with the process's maps
# beside them. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
export FEATURES=$W/features.txt
bin=bin/tape-$1
echo "== perf stat, 30 processes"
taskset -c 2 perf stat -r 30 -e cycles:u,cycles:k,instructions:k,page-faults,task-clock $bin "${H[@]}" -o /dev/shm/3743-kern.o 2>&1 | grep -E "cycles|instructions|page-faults|task-clock|elapsed" | cut -c1-80
echo "== the kernel's cycles by symbol (200 processes)"
cat /proc/sys/kernel/kptr_restrict /proc/sys/kernel/perf_event_paranoid | tr '\n' ' '; echo
perf record -q -e cycles:k -c 20011 -o /dev/shm/3743-kern.data -- bash -c 'for i in $(seq 200); do taskset -c 2 '"$bin ${H[*]}"' -o /dev/shm/3743-kern.o; done' > /dev/null 2>&1
perf report -i /dev/shm/3743-kern.data --no-children --percent-limit 1.2 --stdio --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -45
echo "== page faults of one process by 2 MB of address"
perf record -q -e page-faults -c 1 -d -o /dev/shm/3743-kern.data -- taskset -c 2 $bin "${H[@]}" -o /dev/shm/3743-kern.o > /dev/null 2>&1
perf script -i /dev/shm/3743-kern.data -F addr,ip,sym 2>/dev/null | awk '{ a = strtonum("0x" $1); r = int(a / 2097152); n[r] += 1; s[r " " $3] += 1 } END { for (r in n) { printf "%6d faults at %x..:", n[r], r * 2097152; best = ""; for (k in s) { split(k, p, " "); if (p[1] == r && s[k] > n[r] / 6) best = best " " p[2] "(" s[k] ")" } print best } }' | sort -rn | head -40
rm -f /dev/shm/3743-kern.data /dev/shm/3743-kern.o
