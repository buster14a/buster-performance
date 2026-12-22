#!/bin/bash
# cost.sh : compile cost of sqlite3.c, 15 interleaved runs of each driver, then where the optimizing driver's cycles go
export LC_ALL=C; F="-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c sqlite3.c"
for r in $(seq 15); do for a in wfcc opt_s3 opt_s4; do o=; [ $a = wfcc ] || o="-O2 --opt-strict"
  perf stat -x, -e cycles:u,instructions:u,cycles:k,task-clock -o /dev/shm/cs.$$ taskset -c 2 ./$a $o $F -o /dev/shm/cs.$$.o || echo fail
  echo "$a $r $(grep -E 'cycles|instr|task' /dev/shm/cs.$$ | cut -d, -f1 | tr '\n' ' ')"; done; done
for a in opt_s3 opt_s4; do perf record -q -e cycles:u -c 20011 -o /dev/shm/pc.$a taskset -c 2 ./$a -O2 --opt-strict $F -o /dev/shm/cs.$$.o 2>/dev/null; echo "== $a"; perf report -i /dev/shm/pc.$a --stdio -n 2>/dev/null | grep -v '^#' | grep -v '^$' | awk '{print $2, $NF}' | head -70; done
rm -f /dev/shm/cs.$$ /dev/shm/cs.$$.o
