#!/usr/bin/env bash
set -uo pipefail
B=$HOME/buster-fast-bench/5702-claude
S=/dev/shm/5702-claude/smoke; mkdir -p $S; cd $S
clang -O2 -Wall -Wextra -Werror $B/scripts/runlist.c -o $B/bin/runlist || exit 1
T=$B/inputs/c-testsuite/tests/single-exec/00010.c
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
F="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C/sqlite"
$B/bin/compiler-tape -w -c $T -o t.o; echo "tape ctest $?"
$B/bin/buster-wf-cc -w -c $T -o w.o; echo "wf ctest $?"
$B/bin/compiler-tape -w $F -c $B/dl/speedtest1.c -o st_t.o; echo "tape speedtest1 $?"
$B/bin/buster-wf-cc -w $F -c $B/dl/speedtest1.c -o st_w.o; echo "wf speedtest1 $?"
$B/bin/compiler-tape -w $F -c $C/sqlite/sqlite3.c -o sq_t.o; echo "tape sqlite3 $?"
clang -O2 -w $F -c $B/dl/speedtest1.c -o st_c.o; echo "clang speedtest1 $?"
clang -### -no-pie t.o -o t 2> shape.txt; grep '^ *"' shape.txt | head -2
line=$(grep '^ *"' shape.txt | sed 's#^ *"[^"]*"#'"$B/bin/buster-ld"'#')
eval "$line"; echo "buster-ld tape obj $?"; ./t; echo "run $?"
clang -### -no-pie sq_t.o st_c.o -lm -ldl -lpthread -o st 2> shape2.txt
line=$(grep '^ *"' shape2.txt | sed 's#^ *"[^"]*"#'"$B/bin/buster-ld"'#')
eval "$line"; echo "buster-ld tape sqlite + clang O2 harness $?"; ./st --memdb --verify --size 5 | tail -3
taskset -c 2 perf stat -x, -e duration_time,task-clock,cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults -- $B/bin/buster-wf-cc -w $F -c $C/sqlite/sqlite3.c -o sq_w.o 2>&1 | tail -8
mkdir -p lb && cd lb && $B/bin/compiler-tape --lanes 1 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $B/inputs/lua/src/lapi.c $B/inputs/lua/src/lgc.c; echo "tape batch $?"; ls
