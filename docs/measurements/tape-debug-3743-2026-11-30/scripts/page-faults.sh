#!/bin/bash
# page-faults.sh NAME: on the 9700X, under the lock in one hold: which lines of bin/head take sqlite3.c's page faults, for
# -c --tape and for -c -g --tape (every fault of 20 compiles sampled), into page-faults-NAME/.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
cd "$W"
O=page-faults-$1
mkdir -p $O
for t in plain g; do
  g=; [ $t = g ] && g=-g
  cat > /dev/shm/3743-debug-loop.sh <<LOOP
#!/bin/bash
for i in \$(seq 20); do $W/bin/head -c $g --tape ${H[@]} -o /dev/shm/3743-debug-p.o; done
LOOP
  chmod +x /dev/shm/3743-debug-loop.sh
  taskset -c 2 perf record -q -e page-faults -c 1 -o /dev/shm/3743-debug-$t.data /dev/shm/3743-debug-loop.sh 2> /dev/null
  perf report -i /dev/shm/3743-debug-$t.data --no-children --sort symbol,srcline --stdio 2> /dev/null | grep -v "^#" | grep -v "^$" > $O/$t-lines.txt
  perf report -i /dev/shm/3743-debug-$t.data --no-children --sort symbol --stdio 2> /dev/null | grep -v "^#" | grep -v "^$" > $O/$t-symbols.txt
done
rm -f /dev/shm/3743-debug-*
