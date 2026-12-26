#!/bin/bash
# ps8.sh ROUNDS "CORPORA" COPIES ARM...: as ps6.sh, with COPIES fresh copies of each binary; the lines carry the copy as a sixth field
export LC_ALL=C; I=$(realpath ../claude-6075-t2-sweep-f878213d255124ed/wavefront-inputs); n=$1; C=$2; K=$3; shift 3; W=$(mktemp -d /dev/shm/6075.XXXX); P="${PADS:-0 528 1584 2640}"; mkdir $W/o
M=$I/corpus/libc/musl; G=$I/corpus/musl-generated/obj; Q=$I/corpus/sqlite; EV=${EV:-cycles:u,cycles:k,instructions:u,page-faults,branch-misses:u}
for ((k = 0; k < K; k += 1)); do for p in $P; do for a in "$@"; do cp pads/$a-$p $W/$a-$p-$k; done; done; done
one() { local c=$1 r=$2 a=$3 p=$4 k=$5; shift 5; perf stat -x, -r $r -e $EV taskset -c 2 $W/$a-$p-$k -O2 "$@" 2>&1 | awk -F, -v c=$c -v a=$a -v p=$p -v k=$k 'NF>3{printf "%s %s %s %s %s %s\n", c, $3, a, p, $1, k} /error/{print "# " $0}'; }
for ((r = 0; r < n; r += 1)); do for ((k = 0; k < K; k += 1)); do for p in $P; do for a in $([ $(((r + k) % 2)) = 0 ] && echo "$@" || echo "$@" | tr ' ' '\n' | tac); do for c in $C; do cd $W/o; case $c in
ctest220) one $c 8 $a $p $k -w -c $I/c-testsuite/tests/single-exec/*.c;;
musl1336) one $c 2 $a $p $k -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$G/src/internal -I$M/src/include -I$M/src/internal -I$G/include -I$M/include -c $(find $M/src -name '*.c' | sort);;
lua33) one $c 4 $a $p $k -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls $I/lua/src/*.c | grep -v luac.c);;
sqlite3) one $c 2 $a $p $k -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$Q $Q/sqlite3.c;;
esac; done; done; done; done; done; rm -rf $W
