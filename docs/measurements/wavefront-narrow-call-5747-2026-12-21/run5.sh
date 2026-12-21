#!/usr/bin/env bash
# main 6141fb5 versus head ee77555 (#5749, #5747): builds under the lock, a quick instructions:u check, the gates on
# head (one grant per gate), the paired benchmarks (one grant per wf_bench run) into pair5/, then perf counters.
W=/home/david/buster-fast-bench/5669-claude
B=6141fb52068cd058a4313f529e12efd0c45083f9
H=ee775552511d126b127bf3e2888706fef9fbec58
c=$W/inputs/corpus
cd $W/buster && git fetch -q https://github.com/buster14a/buster main claude/awesome-cerf-3gigyo-5669 || { echo FETCH-FAILED; exit 1; }
git -C $W/base checkout -q --detach $B && git -C $W/head checkout -q --detach $H || { echo CHECKOUT-FAILED; exit 1; }
git -C $W/base log -1 --format='base %H'; git -C $W/head log -1 --format='head %H'
$W/lock.sh timeout -k 5 600 bash $W/build.sh base 0 16 32 48 1040 > /dev/null || { echo BUILD-BASE-FAILED; exit 1; }
$W/lock.sh timeout -k 5 600 bash $W/build.sh head 0 16 32 48 1040 > /dev/null || { echo BUILD-HEAD-FAILED; exit 1; }
echo BUILD-DONE
for arm in base head; do
  printf 'insns %s ' $arm
  $W/lock.sh timeout 120 taskset -c 2 perf stat -x, -r 10 -e instructions:u,branches:u $W/bin/$arm/buster-wf-cc-p0 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$c/sqlite $c/sqlite/sqlite3.c -o /dev/shm/5669-q.o 2>&1 | grep -E "instructions|branches" | cut -d, -f1,3 | tr '\n' ' '
  echo
done
echo INSNS-DONE
sh $W/gates.sh head || { echo GATES-FAILED; exit 1; }
bash $W/pair.sh $W/pair5
bash $W/perf.sh 0 > $W/perf5.log 2>&1; echo "perf rc=$?"
echo RUN5-DONE
