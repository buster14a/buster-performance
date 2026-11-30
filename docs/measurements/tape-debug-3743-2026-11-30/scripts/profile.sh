#!/bin/bash
# profile.sh: on the 9700X, under the lock in one hold: where -g's cycles go. 300 compiles of sqlite3.c each by
# bin/head's -c --tape and its -c -g --tape, sampled every 100,000 user cycles (below the host's throttling), by symbol.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
cd "$W"
for t in plain g; do
  g=; [ $t = g ] && g=-g
  cat > /dev/shm/3743-debug-loop.sh <<LOOP
#!/bin/bash
for i in \$(seq 300); do $W/bin/head -c $g --tape ${H[@]} -o /dev/shm/3743-debug-p.o; done
LOOP
  chmod +x /dev/shm/3743-debug-loop.sh
  taskset -c 2 perf record -q -e cycles:u -c 100000 -o /dev/shm/3743-debug-$t.data /dev/shm/3743-debug-loop.sh 2> /dev/null
  echo "== $t: cycles:u by symbol (300 compiles)"
  perf report -i /dev/shm/3743-debug-$t.data --no-children --sort dso,symbol --stdio 2> /dev/null | grep -v "^#" | grep -v "^$" | head -70
  taskset -c 2 perf record -q -e instructions:u -c 200000 -o /dev/shm/3743-debug-$t.data /dev/shm/3743-debug-loop.sh 2> /dev/null
  echo "== $t: instructions:u by symbol (300 compiles)"
  perf report -i /dev/shm/3743-debug-$t.data --no-children --sort dso,symbol --stdio 2> /dev/null | grep -v "^#" | grep -v "^$" | head -70
done
rm -f /dev/shm/3743-debug-*
