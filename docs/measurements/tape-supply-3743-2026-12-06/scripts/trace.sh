#!/bin/bash
# trace.sh COMPILER TAG: the compile's instruction stream, from the study build whose SIGTRAP handler writes every
# instruction's address (BUSTER_STUDY_TRACE). One hold for a small unit, which gives the cost of a step; one for
# sqlite3.c if that cost puts the whole trace under five minutes; one to compress the trace. Not a timing run.
set -u
C=$1; tag=$2
D=/dev/shm/3743-claude-next
L=$HOME/buster-fast-bench/3743-claude-next
SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
T=$D/trace-$tag; mkdir -p $T $L/trace
lock() { EXCLUSIVE_OWNER=claude-next-3743 EXCLUSIVE_TITLE='tape path: the next architectural improvement (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 "$@"; }
count() { od -A n -t u8 -N 8 $1 | tr -d ' '; }
echo "== $(date -u +%FT%TZ) compiler $C"; sha256sum $C | cut -c1-16; cat /proc/loadavg
printf 'int add(int a, int b) { return a + b; }\nint main(void) { int s = 0; for (int i = 0; i < 10; i += 1) s = add(s, i); return s; }\n' > $T/hello.c
cd $T
ns=$(BUSTER_STUDY_TRACE=$T/hello.t32 lock 60 bash -c 'start=$(date +%s%N); taskset -c 3 $0 --tape -c hello.c -o hello.o; end=$(date +%s%N); echo $((end - start))' $C | tail -1)
n=$(count $T/hello.t32)
per=$(( ns / n ))
echo "hello: $n instructions, $(( ns / 1000000 )) ms, $per ns a step, object $(sha256sum hello.o | cut -c1-12)"
rm -f $T/hello.t32
if [ $per -lt 1700 ]; then
  cd $SQ
  ns=$(BUSTER_STUDY_TRACE=$T/sqlite3.t32 lock 420 bash -c 'start=$(date +%s%N); taskset -c 3 $0 --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c -o $1/sqlite3.o; end=$(date +%s%N); echo $((end - start))' $C $T | tail -1)
  n=$(count $T/sqlite3.t32)
  echo "sqlite3: $n instructions, $(( ns / 1000000 )) ms, object $(sha256sum $T/sqlite3.o | cut -c1-12) $(readelf -p .comment $T/sqlite3.o | grep -o 'buster.*')"
  lock 300 bash -c "head -c $(( 8 + 4 * n )) $T/sqlite3.t32 | zstd -q -T8 -9 --long=27 -o $L/trace/sqlite3-$tag.t32.zst -f"
  ls -la $L/trace/sqlite3-$tag.t32.zst
else
  echo "a step is too slow for the whole trace"
fi
rm -rf $T
echo "== $(date -u +%FT%TZ) done"; cat /proc/loadavg
