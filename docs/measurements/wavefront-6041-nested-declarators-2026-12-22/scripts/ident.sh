#!/bin/bash
# ident.sh: objects of the corpora, base against head
C=/tmp/wf-inputs/corpus; O=/dev/shm/ident; mkdir -p $O/base $O/head; B=/tmp/claude-0/s/290102975860/scratchpad/ib; H=/tmp/claude-0/s/290102975860/scratchpad/ih
one() { a=$1; T=$2; d=$O/$a; mkdir -p $d/{lua,musl,ct,val}; X=$T/buster-wf-cc
$X -O0 -c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION $C/sqlite/sqlite3.c -o $d/sqlite.o; $X -O0 -c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C/sqlite $C/sqlite/shell.c -o $d/shell.o
M=$C/libc/musl; G=$C/musl-generated/obj
for f in $(ls /tmp/wf-inputs/lua/src/*.c); do $X -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $f -o $d/lua/$(basename $f).o; done
for f in $(find $M/src -name '*.c' | sort); do $X -w -std=c99 -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$G/src/internal -I$M/src/include -I$M/src/internal -I$G/include -I$M/include -c $f -o $d/musl/$(echo ${f#$M/src/} | tr / _).o 2>/dev/null; done
for f in $(find /tmp/wf-inputs/c-testsuite/tests -name '*.c'); do $X -w -c $f -o $d/ct/$(basename $f).o 2>/dev/null; done
for f in $V/*.c; do $X -w -c $f -o $d/val/$(basename $f).o 2>/dev/null; done; }
export V=/home/user/base/tests/wavefront/values
one base $B & one head $H & wait
echo "$(find $O/base -name '*.o' | wc -l) base, $(find $O/head -name '*.o' | wc -l) head"; diff -rq $O/base $O/head | head -20; [ "$1" = keep ] || rm -r $O
