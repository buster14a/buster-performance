#!/bin/bash
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; D=/dev/shm/5994p; mkdir -p $D
arms=(base-0 head-0 base-16 head-16 base-32 head-32 base-48 head-48); n=8
for a in "${arms[@]}"; do cp $a $D/$a; chmod +x $D/$a; $D/$a -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION=1 -c sqlite3.c -o $D/$a.o || exit 1; done
for ((r=0;r<40;r++)); do for ((i=0;i<n;i++)); do a=${arms[$(( ((r%2 ? n-1-i : i) + r) % n ))]}
  perf stat -x, -e cycles:u,instructions:u,branch-misses:u,cycles:k -o $D/st taskset -c 2 $D/$a -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION=1 -c sqlite3.c -o $D/x.o 2> $D/err; s=$?
  echo "$a $s $(grep -E 'cycles|instr|branch' $D/st | cut -d, -f1 | tr '\n' ' ')"; done; done
rm -r $D
