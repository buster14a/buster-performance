#!/usr/bin/env bash
# main 6141fb5 (bin/base) versus head b724cfc (#5749): head build under the lock, a quick instructions:u check, the gates
# on head (one grant per gate), the paired benchmarks into pair7/ (musl as main's 9700x.yml: 1268 units without
# src/complex), then perf counters at p0, p16 and p48.
W=/home/david/buster-fast-bench/5669-claude
H=b724cfc911eada8d16472e5cf0e61f81085086f7
c=$W/inputs/corpus
cd $W/buster && git fetch -q https://github.com/buster14a/buster claude/awesome-cerf-3gigyo-5669 || { echo FETCH-FAILED; exit 1; }
git -C $W/head checkout -q --detach $H || { echo CHECKOUT-FAILED; exit 1; }
git -C $W/base log -1 --format='base %H'; git -C $W/head log -1 --format='head %H'
$W/lock.sh timeout -k 5 600 bash $W/build.sh head 0 16 32 48 1040 > /dev/null || { echo BUILD-HEAD-FAILED; exit 1; }
echo BUILD-DONE
for arm in base head; do
  printf 'insns %s ' $arm
  $W/lock.sh timeout 120 taskset -c 2 perf stat -x, -r 10 -e instructions:u,branches:u $W/bin/$arm/buster-wf-cc-p0 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$c/sqlite $c/sqlite/sqlite3.c -o /dev/shm/5669-q.o 2>&1 | grep -E "instructions|branches" | cut -d, -f1,3 | tr '\n' ' '
  echo
done
echo INSNS-DONE
sh $W/gates.sh head || { echo GATES-FAILED; exit 1; }
bash $W/pair.sh $W/pair7
for n in 0 16 48; do bash $W/perf.sh $n > $W/perf7-p$n.log 2>&1; done; echo "perf done"
echo RUN7-DONE
