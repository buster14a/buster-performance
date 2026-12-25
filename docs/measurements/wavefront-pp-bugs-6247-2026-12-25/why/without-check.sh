#!/bin/bash
D=$PWD; I=$(cd ../claude-6247-sweep-4bc33bbec4a49482 && pwd)/wavefront-inputs; W=$(mktemp -d /dev/shm/v46247.XXXX); cd $W
Q="-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$I/corpus/sqlite $I/corpus/sqlite/sqlite3.c -o sqlite3.o"
H="-w -c -I$I/corpus/sqlite $I/corpus/sqlite/shell.c -o shell.o"
C="-w -c $(ls $I/c-testsuite/tests/single-exec/*.c | tr '\n' ' ')"
for r in 1 2 3 4 5 6 7 8; do
 o="main head nochk"; [ $((r%2)) = 0 ] && o="nochk head main"
 for v in $o; do for p in p0 p528 p1056 p1584 p2112 p2640 p3168 p3696; do cp $D/$v-$p.x $r-$v-$p.x; done; done
 for p in p0 p528 p1056 p1584 p2112 p2640 p3168 p3696; do for c in Q C H; do for v in $o; do
  n=20; [ $c = Q ] && n=9
  taskset -c 2 perf stat -x, -r $n -e cycles,instructions:u -o s.txt ./$r-$v-$p.x ${!c} >/dev/null 2>&1; grep , s.txt | sed "s/^/$r,$c,$p,$v,/" >> $D/out.csv; done; done; done; rm -f $r-*.x; done
rm -rf $W; echo done > $D/finished
