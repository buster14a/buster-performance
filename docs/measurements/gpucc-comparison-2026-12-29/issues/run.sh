#!/bin/bash
cd "$(dirname "$0")"; mkdir -p out; for f in idx rot sha256_as_is sha256_once; do for a in cc opt; do case $a in cc) C="./buster-cc -w -c";; opt) C="./buster-opt --wf-opt -O2 -w -c";; esac; $C -Iin/inc in/$f.c -o out/$f.$a.o || echo "FAIL $f $a"; done; done
for f in in/asm_*.c; do b=$(basename $f .c); for a in cc opt; do case $a in cc) C="./buster-cc -w -c";; opt) C="./buster-opt --wf-opt -O2 -w -c";; esac; $C $f -o out/$b.$a.o > out/x.log 2>&1 && echo "ok $a $b" || echo "REFUSED $a $b $(head -1 out/x.log | cut -c1-170)"; done; done
echo "== patched"; R=$PWD; . ./proj.sh
for f in idx rot sha256_as_is sha256_once; do ./buster-opt-patched --wf-opt -O2 --opt-verify -w -c -Iin/inc in/$f.c -o out/$f.patched.o || echo "FAIL $f patched"; done
for P in zlib lua mbedtlsu sqlite; do proj $P; for a in opt opt-patched; do o=$R/out/$a/$P; mkdir -p $o; v=; [ $a = opt-patched ] && v=--opt-verify; (cd $D; echo $FILES | tr ' ' '\n' | xargs -P 8 -I{} sh -c "$R/buster-$a --wf-opt -O2 $v -w -c $FLAGS {} -o $o/\$(echo {} | tr / _).o || echo FAIL $a {}"); echo "$a $P $(ls $o | wc -l)"; done; done
proj sqlite; cd $D; for a in opt opt-patched opt opt-patched; do perf stat -x, -e instructions:u,cycles:u -r 10 taskset -c 2 $R/buster-$a --wf-opt -O2 -w -c $FLAGS sqlite3.c -o /dev/shm/gpucc-issues.o 2>&1 | cut -d, -f1,3,4 | sed "s/^/$a /"; done; rm -f /dev/shm/gpucc-issues.o
