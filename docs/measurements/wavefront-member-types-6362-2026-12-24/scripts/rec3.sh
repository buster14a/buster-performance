#!/bin/bash
# rec.sh DIR OUT.gz PERIOD ROUNDS ARM=BINARY...: addresses sampled every PERIOD user instructions in sqlite3.c (sq) and Lua's 33 files (lu)
export LC_ALL=C; D=$1; O=$2; P=$3; N=$4; shift 4; I=$D/wavefront-inputs; W=/dev/shm/6089-rec; rm -rf $W; mkdir -p $W; : > $W/all
SQ=(-O2 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$I/corpus/sqlite $I/corpus/sqlite/sqlite3.c -o $W/sq.o)
LU=(-O2 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c); for f in $I/lua/src/*.c; do case $f in */luac.c) ;; *) LU+=($f);; esac; done
for a in "$@"; do cp ${a#*=} $W/${a%%=*}; chmod +x $W/${a%%=*}; done; cd $W
for ((r=0;r<N;r++)); do for a in "$@"; do n=${a%%=*}; for c in $CORP; do [ $c = sq ] && x=("${SQ[@]}") || x=("${LU[@]}")
  taskset -c 2 perf record -q -e instructions:u -c $((P + 1237 * r)) -o $W/p.data $W/$n "${x[@]}" > /dev/null 2>&1; echo "= $n $c $r $((P + 1237 * r))" >> $W/all; perf script -i $W/p.data -F ip 2>/dev/null | tr -d ' ' | sort | uniq -c >> $W/all; done; done; done
gzip -c $W/all > $O; rm -rf $W
