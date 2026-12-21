#!/bin/bash
# buster#5574 paired gate: base (main e5323c4) vs head, sqlite3.c and shell.c, hot placements 0/16/1040.
set -u
D=$HOME/buster-fast-bench/5574-claude
cd "$D/ship" || exit 1
chmod +x wf-* wf_bench
for b in wf-base-p0 wf-base-p16 wf-base-p1040 wf-head-p0 wf-head-p16 wf-head-p1040; do
    ./$b -c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I. sqlite3.c -o /dev/shm/5574-check-$b.o || { echo "CHECK FAIL $b"; exit 1; }
done
cmp /dev/shm/5574-check-wf-base-p0.o /dev/shm/5574-check-wf-head-p0.o && echo "sqlite3.o identical base/head"
rm -f /dev/shm/5574-check-*.o
export EXCLUSIVE_OWNER=claude-5574 EXCLUSIVE_TITLE="GitHub issue #5574" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5574
for n in 0 16 1040; do
    for u in sqlite3 shell; do
        bytes=$(stat -c %s $u.c)
        echo "=== placement $n unit $u"
        ~/buster-fast-bench/exclusive.sh timeout 900 ./wf_bench --reps 31 --bytes $bytes --raw "$D/raw-$u-p$n.txt" --pair --repeat 2 -- \
            base ./wf-base-p$n -c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I. $u.c -o /dev/shm/5574-a-$u.o ::: \
            head ./wf-head-p$n -c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I. $u.c -o /dev/shm/5574-b-$u.o
        status=$?
        echo "=== exit $status placement $n unit $u"
    done
done
rm -f /dev/shm/5574-*.o
echo "=== all done"
