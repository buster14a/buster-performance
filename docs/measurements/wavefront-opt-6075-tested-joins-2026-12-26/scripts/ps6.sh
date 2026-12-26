#!/bin/bash
# ps5.sh ROUNDS "CORPORA" NAME...: user and kernel cycles, instructions and page faults of whole corpora, one process each as in the sweep, for pads/NAME-*
export LC_ALL=C; I=$(realpath ../claude-6075-s2-sweep-24bef9a196ba8565/wavefront-inputs); n=$1; C=$2; shift 2; W=$(mktemp -d /dev/shm/6075.XXXX); P="${PADS:-0 528 1584 2640}"; mkdir $W/o
M=$I/corpus/libc/musl; G=$I/corpus/musl-generated/obj; Q=$I/corpus/sqlite; rh="-isystem $(clang -print-resource-dir)/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include -I/usr/include/freetype2 -I/usr/include/libpng16"
rf=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $rh)
for p in $P; do for a in "$@"; do cp pads/$a-$p $W/; done; done
one() { local c=$1 k=$2 a=$3 p=$4; shift 4; perf stat -x, -r $k -e cycles:u,cycles:k,instructions:u,page-faults,branch-misses:u taskset -c 2 $W/$a-$p -O2 "$@" 2>&1 | awk -F, -v c=$c -v a=$a -v p=$p 'NF>3{printf "%s %s %s %s %s\n", c, $3, a, p, $1} /error/{print "# " $0}'; }
for ((r = 0; r < n; r += 1)); do for p in $P; do for a in $([ $((r % 2)) = 0 ] && echo "$@" || echo "$@" | tr ' ' '\n' | tac); do for c in $C; do cd $W/o; case $c in
ctest220) one $c 12 $a $p -w -c $I/c-testsuite/tests/single-exec/*.c;;
musl1336) one $c 4 $a $p -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$G/src/internal -I$M/src/include -I$M/src/internal -I$G/include -I$M/include -c $(find $M/src -name '*.c' | sort);;
lua33) one $c 8 $a $p -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls $I/lua/src/*.c | grep -v luac.c);;
sqlite3) one $c 4 $a $p -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$Q $Q/sqlite3.c;;
shell) one $c 8 $a $p -w -c -I$Q $Q/shell.c;;
raddbg|radbin) cd $I/raddebugger/build; one $c 3 $a $p "${rf[@]}" ../src/$c/${c}_main.c -o $W/o/x.o;;
lnk) cd $I/raddebugger/build; one $c 3 $a $p "${rf[@]}" ../src/linker/lnk.c -o $W/o/x.o;;
esac; done; done; done; done; rm -rf $W
