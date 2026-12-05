#!/bin/bash
# prof3.sh COMPILER CPUS SPLIT_US: the piped compile of sqlite3.c profiled by thread; the front's thread's samples
# before and after SPLIT_US microseconds from its first sample. 60 compiles; under the lock by the caller.
set -u
C=$1; cpus=$2; split=$3
S=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
W=/dev/shm/3743-claude-fable/prof3
mkdir -p $W
cd $S
opts="--tape-pipe -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c"
for i in 1 2 3; do taskset -c $cpus $C $opts -o $W/a.o; done
BUSTER_TAPE_PIPE_TRACE=1 taskset -c $cpus $C $opts -o $W/a.o 2>&1 | grep "window 7 \|window 0 \|entry\|written"
for i in $(seq 1 60); do
  taskset -c $cpus perf record -q -e cycles -c 10007 -o $W/perf.$i.data $C $opts -o $W/a.o 2>/dev/null
  perf script -i $W/perf.$i.data -F pid,tid,time,ip,sym 2>/dev/null | awk -v cut_us=$split '
    { n=split($1, ids, "/"); pid=ids[1]; tid=ids[2]; t=$2; sub(":","",t); sym=$4; if (sym=="") sym="?";
      if (pid==tid) { who="main" } else { if (!(tid in first)) first[tid]=t; who=((t-first[tid])*1e6 < cut_us) ? "front-early" : "front-late" }
      print who "\t" sym }' >> $W/all.txt
done
for who in main front-early front-late; do
  total=$(grep -c "^$who	" $W/all.txt)
  echo "== $who: $total samples of $(wc -l < $W/all.txt)"
  grep "^$who	" $W/all.txt | cut -f2 | sort | uniq -c | sort -rn | head -${TOP:-28} | awk -v t=$total '{printf "%7.2f%%  %s\n", 100*$1/t, $2}'
done
rm -rf $W
