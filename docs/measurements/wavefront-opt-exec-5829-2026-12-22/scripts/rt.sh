#!/bin/bash
# rt.sh ROUND WHAT SIZE : one round of st or lua, every arm and link order, arms rotated by the round; prints one line a run
r=$1; w=$2; n=$3; arms=(o0 opt fold cl2); export LC_ALL=C
one() { # LABEL COMMAND...
  l=$1; shift; perf stat -x, -e cycles:u,instructions:u,branch-misses:u -o /dev/shm/rt.$$ taskset -c 2 "$@" > /dev/shm/rt.out.$$ 2>&1; s=$?
  echo "$l $(grep -E 'cycles|instructions|branch' /dev/shm/rt.$$ | cut -d, -f1 | tr '\n' ' ') $s $(md5sum < /dev/shm/rt.out.$$ | cut -c1-8)"
}
for o in 0 1 2; do for i in 0 1 2 3; do a=${arms[$(((i + r + o) % 4))]}
  if [ $w = st ]; then one "st $o $a $r" ./$a.st.$o --size $n --verify --testset main; else for s in arithmetic calls closures strings tables; do one "$s $o $a $r" ./$a.lua.$o $s.lua; done; fi
done; done
rm -f /dev/shm/rt.$$ /dev/shm/rt.out.$$
