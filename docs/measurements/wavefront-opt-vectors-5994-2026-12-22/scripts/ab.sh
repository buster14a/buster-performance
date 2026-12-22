#!/bin/bash
# ab.sh cost|rad : one hold's rounds. Arms in rotated order, outputs in /dev/shm, every exit status checked.
export LC_ALL=C; cd "$(dirname "$0")" || exit 1
D=/dev/shm/5994v; mkdir -p $D
ev=cycles:u,instructions:u,branch-misses:u,cycles:k
one() { # LABEL COMMAND...
  local l=$1; shift
  perf stat -x, -e $ev -o $D/st taskset -c 2 "$@" > /dev/null 2> $D/err; local s=$?
  echo "$l $s $(grep -E 'cycles|instr|branch' $D/st | cut -d, -f1 | tr '\n' ' ')"
}
if [ "$1" = kern ]; then
  mkdir -p $D; for a in base head clang; do cp rad/k-$a $D/; chmod +x $D/k-$a; done
  for r in 1 2 3 4 5 6 7; do for k in 0 1 2 3; do for a in base head clang; do one k$k-$a $D/k-$a $k 20000; done; done; done
  rm -rf $D; exit 0
fi
if [ "$1" = cost ]; then
  arms=(base-1 head-1 base-2 head-2 base-3 head-3 base-4 head-4); rounds=20
  for a in "${arms[@]}"; do cp opt-${a%-*} $D/opt-$a; chmod +x $D/opt-$a; done
  for a in "${arms[@]}"; do $D/opt-$a -O2 --opt-strict -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION=1 -c sqlite3.c -o $D/$a.o || exit 1; done
  sha256sum $D/*.o | cut -c1-16 | sort | uniq -c
else
  arms=(base.0 head.0 base.1040 head.1040 base.4112 head.4112); rounds=6
  for a in "${arms[@]}"; do cp rad/$a $D/$a; chmod +x $D/$a; done; cp rad/input $D/input
fi
n=${#arms[@]}
for ((r=0;r<rounds;r++)); do for ((i=0;i<n;i++)); do a=${arms[$(( ((r%2 ? n-1-i : i) + r) % n ))]}
  if [ "$1" = cost ]; then one $a $D/opt-$a -O2 --opt-strict -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION=1 -c sqlite3.c -o $D/$a.out.o
  else one $a $D/$a --rdi $D/input --out:$D/$a.rdi; fi
done; done
[ "$1" = cost ] || sha256sum $D/*.rdi | cut -c1-16 | sort | uniq -c
rm -rf $D
