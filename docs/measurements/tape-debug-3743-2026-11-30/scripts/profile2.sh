#!/bin/bash
# profile2.sh NAME: on the 9700X, under the lock in one hold: 300 compiles of sqlite3.c each by bin/head's -c --tape
# and its -c -g --tape, sampled every 100,000 user instructions; every symbol's share, and the annotated instructions
# of the functions named in $ANNOTATE (space-separated), into profile2-NAME/.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
cd "$W"
O=profile2-$1
mkdir -p $O
EVENT=${EVENT:-instructions:u}
PERIOD=${PERIOD:-100000}
for t in plain g; do
  g=; [ $t = g ] && g=-g
  cat > /dev/shm/3743-debug-loop.sh <<LOOP
#!/bin/bash
for i in \$(seq 300); do $W/bin/head -c $g --tape ${H[@]} -o /dev/shm/3743-debug-p.o; done
LOOP
  chmod +x /dev/shm/3743-debug-loop.sh
  taskset -c 2 perf record -q -e $EVENT -c $PERIOD -o /dev/shm/3743-debug-$t.data /dev/shm/3743-debug-loop.sh 2> /dev/null
  perf report -i /dev/shm/3743-debug-$t.data --no-children --sort symbol --stdio 2> /dev/null | grep -v "^#" | grep -v "^$" > $O/$t-symbols.txt
  for f in $ANNOTATE; do
    perf annotate -i /dev/shm/3743-debug-$t.data --stdio -l --no-source -s $f 2> /dev/null > $O/$t-$f.txt
  done
done
rm -f /dev/shm/3743-debug-*
