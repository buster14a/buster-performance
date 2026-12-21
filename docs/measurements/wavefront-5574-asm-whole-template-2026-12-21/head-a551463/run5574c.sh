#!/bin/bash
# buster#5574 paired gate at the PR head a551463 vs main e8d332a: sqlite3.c and shell.c, hot placements 0/16/1040,
# each cell one lock hold with wf_bench --pair, then perf stat user instructions/cycles for both arms.
set -u
D=$HOME/buster-fast-bench/5574-claude/r2
cd "$D/ship" || exit 1
chmod +x wf-* wf_bench
for b in wf-base-p0 wf-base-p16 wf-base-p1040 wf-head-p0 wf-head-p16 wf-head-p1040; do
    ./$b --version > /dev/null 2>&1 || ./$b -c -w -x c /dev/null -o /dev/shm/5574c-null-$b.o || { echo "CHECK FAIL $b"; exit 1; }
done
rm -f /dev/shm/5574c-*.o
export EXCLUSIVE_OWNER=claude-5574 EXCLUSIVE_TITLE="GitHub issue #5574" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5766
F="-c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I."
for n in 0 16 1040; do
    for u in sqlite3 shell; do
        bytes=$(stat -c %s $u.c)
        echo "=== placement $n unit $u"
        ~/buster-fast-bench/exclusive.sh timeout 900 bash -c "
            ./wf_bench --reps 31 --bytes $bytes --raw '$D/raw-$u-p$n.txt' --pair --repeat 2 -- \
                base ./wf-base-p$n $F $u.c -o /dev/shm/5574c-a-$u.o ::: head ./wf-head-p$n $F $u.c -o /dev/shm/5574c-b-$u.o || exit 1
            cmp /dev/shm/5574c-a-$u.o /dev/shm/5574c-b-$u.o && echo 'objects identical'
            for v in base head; do taskset -c 2 perf stat -x, -r 15 -e instructions:u,cycles:u ./wf-\$v-p$n $F $u.c -o /dev/shm/5574c-\$v.o 2>&1 | sed \"s/^/perf \$v /\"; done"
        echo "=== exit $? placement $n unit $u"
    done
done
rm -f /dev/shm/5574c-*.o
echo "=== all done"
