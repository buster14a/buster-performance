#!/usr/bin/env bash
# The pull request's commits (main fd2663b8f, #3952's merge, and lcfinal.patch): built; sqlite3.c's tape instructions,
# three compiles on CPU 2 (the CI baseline's count) and CI's own step; and every RAD unit, Zydis alone and sqlite3.c,
# plain and -g, compiled by main's build (final1, the same front) and this one, objects compared, none leaving the path.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo fetch -q origin main
git -C repo worktree add --detach ../lcfinal fd2663b8f >/dev/null 2>&1
git -C lcfinal log --oneline -1
git -C lcfinal apply "$PWD"/zyd/lcfinal.patch && git -C lcfinal diff --stat | tail -1
./bp-build.sh lcfinal; tail -1 build-lcfinal.log
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
for i in 1 2 3; do
    ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -e instructions:u -o /dev/shm/3743-lcfinal.stat ./lcfinal/build/compiler --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o /dev/shm/3743-lcfinal.o
    echo "sqlite3 instructions $(grep -v '^#' /dev/shm/3743-lcfinal.stat | awk -F, 'NF > 3 {print $1}')"
done
( cd lcfinal && ~/buster-fast-bench/exclusive.sh taskset -c 2 ./build/compiler measure-compile --runs 3 --instructions-baseline tools/ci/compile-instructions-tape.txt -- \
    --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" 2>&1 | tail -4 )
kit=$PWD/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
for g in "" "-g"; do
    for unit in "${rad_units[@]}" zydis_only; do
        name=$(basename $unit)
        for c in final1 lcfinal; do
            ( cd "$kit/raddebugger/build" && BUSTER_TEST_TAPE_BAILS=/dev/shm/3743-lcfinal-$c.bails ~/buster-fast-bench/exclusive.sh taskset -c 2 ~/buster-fast-bench/3743-claude-rad/$c/build/compiler "${rad_flags[@]}" $g "../src/$unit.c" -o /dev/shm/3743-lcfinal-$c.o > /dev/null 2>&1 )
        done
        same=$(cmp -s /dev/shm/3743-lcfinal-final1.o /dev/shm/3743-lcfinal-lcfinal.o && echo same || echo DIFFER)
        echo "$name ${g:-plain}: $same, bails main [$(cat /dev/shm/3743-lcfinal-final1.bails 2>/dev/null | head -c 100)] final [$(cat /dev/shm/3743-lcfinal-lcfinal.bails 2>/dev/null | head -c 100)]"
        rm -f /dev/shm/3743-lcfinal-*.bails /dev/shm/3743-lcfinal-*.o
    done
    for c in final1 lcfinal; do
        BUSTER_TEST_TAPE_BAILS=/dev/shm/3743-lcfinal-$c.bails ~/buster-fast-bench/exclusive.sh taskset -c 2 ./$c/build/compiler --tape -c $g -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o /dev/shm/3743-lcfinal-$c.o > /dev/null 2>&1
    done
    same=$(cmp -s /dev/shm/3743-lcfinal-final1.o /dev/shm/3743-lcfinal-lcfinal.o && echo same || echo DIFFER)
    echo "sqlite3 ${g:-plain}: $same, bails main [$(cat /dev/shm/3743-lcfinal-final1.bails 2>/dev/null | head -c 100)] final [$(cat /dev/shm/3743-lcfinal-lcfinal.bails 2>/dev/null | head -c 100)]"
    rm -f /dev/shm/3743-lcfinal-*.bails /dev/shm/3743-lcfinal-*.o
done
rm -f /dev/shm/3743-lcfinal.stat /dev/shm/3743-lcfinal.o
echo done
} > measure-lcfinal.log 2>&1
