#!/bin/bash
# measure-g.sh ROUNDS: on the 9700X, under the lock in one hold, the baked bin/base and bin/head compilers: sqlite3.c's
# -c --tape and -c -g --tape by each. ROUNDS rounds, each perf stat -r 10 of whole processes on CPU 2, the order
# rotating by round. Then the objects: the two plain ones the same file, each -g one its plain one with debug sections
# added, and what the -g ones' debug sections hold.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
E=task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,page-faults
cd "$W"
echo "base $(cat bin/base.commit) head $(cat bin/head.commit)"
echo "buddyinfo: $(tail -1 /proc/buddyinfo)"
for round in $(seq "$1"); do
  case $((round % 4)) in
    0) order="base head base-g head-g";;
    1) order="head-g base-g head base";;
    2) order="base-g head-g base head";;
    3) order="head base head-g base-g";;
  esac
  for t in $order; do
    g=; b=$t
    case $t in *-g) g=-g; b=${t%-g};; esac
    echo "== round $round $t"
    taskset -c 2 perf stat -x, -r 10 -e $E bin/$b -c $g --tape "${H[@]}" -o /dev/shm/3743-debug-$t.o 2>&1 | cut -d, -f1,3,4
  done
done
echo "== objects"
ls -l /dev/shm/3743-debug-*.o | awk '{ print $5, $9 }'
cmp /dev/shm/3743-debug-base.o /dev/shm/3743-debug-head.o && echo "plain: base's object and head's are the same file"
for t in base head; do
  llvm-objcopy --strip-debug /dev/shm/3743-debug-$t.o /dev/shm/3743-debug-a.o
  llvm-objcopy --strip-debug /dev/shm/3743-debug-$t-g.o /dev/shm/3743-debug-b.o
  cmp /dev/shm/3743-debug-a.o /dev/shm/3743-debug-b.o && echo "$t -g: without its debug sections the object is the plain one"
  echo "$t -g: llvm-dwarfdump --verify: $(llvm-dwarfdump --verify /dev/shm/3743-debug-$t-g.o 2>&1 | tail -1)"
  llvm-dwarfdump --debug-info /dev/shm/3743-debug-$t-g.o > /dev/shm/3743-debug-$t.dump
  echo "$t -g: $(readelf -SW /dev/shm/3743-debug-$t-g.o | awk '$2 ~ /^\.debug_(info|line|addr|abbrev)$/ { printf "%s %d bytes, ", $2, strtonum("0x" $6) }')" \
       "$(grep -c DW_TAG_subprogram /dev/shm/3743-debug-$t.dump) functions, $(grep -c 'DW_TAG_variable' /dev/shm/3743-debug-$t.dump) objects, $(grep -c DW_TAG_typedef /dev/shm/3743-debug-$t.dump) typedefs," \
       "$(grep -c 'DW_TAG_structure_type\|DW_TAG_union_type' /dev/shm/3743-debug-$t.dump) records, $(grep -c DW_TAG_enumeration_type /dev/shm/3743-debug-$t.dump) enums, $(grep -c DW_TAG_pointer_type /dev/shm/3743-debug-$t.dump) pointers"
done
rm -f /dev/shm/3743-debug-*
