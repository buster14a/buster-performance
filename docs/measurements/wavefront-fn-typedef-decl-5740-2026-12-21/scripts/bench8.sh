#!/bin/bash
set -u
D=~/buster-fast-bench/5740-claude
cd /dev/shm/5740a
for arm in main2 head5 head6 head7 main2 head5 head6 head7; do
  echo "== $arm sqlite $(taskset -c 2 perf stat -x, -e instructions:u -r 3 $D/wf-$arm -c -w -I$D/in/sqlite $D/in/sqlite/sqlite3.c -o /dev/shm/5740a/s.o.x 2>&1 >/dev/null | cut -d, -f1) lua $(taskset -c 2 perf stat -x, -e instructions:u -r 3 $D/wf-$arm -c -w $(ls $D/in/lua/*.c) 2>&1 >/dev/null | cut -d, -f1)"
done
cd $D
LB=$(cat in/lua/*.c | wc -c)
./wf_bench --reps 31 --bytes $LB --raw lua8.raw -C /dev/shm/5740a --pair -- main $D/wf-main2 -c -w $(ls $D/in/lua/*.c) ::: h5 $D/wf-head5 -c -w $(ls $D/in/lua/*.c) ::: h6 $D/wf-head6 -c -w $(ls $D/in/lua/*.c) ::: h7 $D/wf-head7 -c -w $(ls $D/in/lua/*.c)
