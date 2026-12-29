#!/bin/bash
# cycle samples of buster-cc over SQLite's shell: p0 often, the other placements less, interleaved
D=$1; O=$2; P=${PERF:-perf}; rm -rf $O; mkdir -p $O; cd $O || exit 1; I=$D/wavefront-inputs/corpus/sqlite
one(){ mkdir -p $O/$2; cd $O/$2; b=$O/cc.$2.$1.$3.$RANDOM; cp $D/$2/$1/buster-cc $b
  taskset -c 2 $P record -q -N -B -e cycles:u -c 100003 -o $O/$2.$1.$3.$RANDOM.data -- bash -c 'b=$1; shift; for i in $(seq 12); do "$b" "$@"; done' x $b -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$I -c $I/shell.c >/dev/null 2>>$O/err
  rm -f $b; }
for r in $(seq 10); do for a in base head head base; do one p0 $a $r; done; done
for r in 1 2 3 4; do for p in p528 p1056 p1584 p2112 p2640 p3168 p3696; do for a in base head head base; do one $p $a $r; done; done; done
ls $O/*.data 2>/dev/null | wc -l; sort $O/err | uniq -c | head -5
