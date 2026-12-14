#!/bin/bash
# measure.sh ROUNDS: on the 9700X, under the lock in one hold, the baked bin/base and bin/head compilers: sqlite3.c's
# -c --tape by each, and bin/head's -c -g --tape. ROUNDS rounds, each perf stat -r 10 of whole processes on CPU 2, the
# order rotating by round. Then the objects: the two plain ones the same file, and the -g one's the plain one's with
# its debug sections taken out.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
E=task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,page-faults
cd "$W"
echo "base $(cat bin/base.commit) head $(cat bin/head.commit)"
echo "buddyinfo: $(tail -1 /proc/buddyinfo)"
for round in $(seq "$1"); do
  case $((round % 3)) in
    0) order="base head head-g";;
    1) order="head head-g base";;
    2) order="head-g base head";;
  esac
  for t in $order; do
    g=; b=$t
    [ $t = head-g ] && { g=-g; b=head; }
    echo "== round $round $t"
    taskset -c 2 perf stat -x, -r 10 -e $E bin/$b -c $g --tape "${H[@]}" -o /dev/shm/3743-debug-$t.o 2>&1 | cut -d, -f1,3,4
  done
done
echo "== objects"
ls -l /dev/shm/3743-debug-*.o | awk '{ print $5, $9 }'
cmp /dev/shm/3743-debug-base.o /dev/shm/3743-debug-head.o && echo "plain: base's object and head's are the same file"
llvm-objcopy --strip-debug /dev/shm/3743-debug-head.o /dev/shm/3743-debug-a.o
llvm-objcopy --strip-debug /dev/shm/3743-debug-head-g.o /dev/shm/3743-debug-b.o
cmp /dev/shm/3743-debug-a.o /dev/shm/3743-debug-b.o && echo "-g: without its debug sections the object is the plain one"
llvm-dwarfdump --verify /dev/shm/3743-debug-head-g.o 2>&1 | tail -1
rm -f /dev/shm/3743-debug-*.o
