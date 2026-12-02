#!/usr/bin/env bash
# The pull request's commit (main dbfdcc07e and final1.patch): built; sqlite3.c's tape instructions, three compiles on
# CPU 2 (the CI baseline's count); and every RAD unit and sqlite3.c, plain and -g, compiled by main's build (grow4)
# and this one, objects compared, none leaving the path.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo fetch -q origin main
git -C repo worktree add --detach ../final1 dbfdcc07e >/dev/null 2>&1
git -C final1 log --oneline -1
git -C final1 apply "$PWD"/zyd/final1.patch && git -C final1 diff --stat | tail -1
./bp-build.sh final1; tail -1 build-final1.log
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
for i in 1 2 3; do
    ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -e instructions:u -o /dev/shm/3743-final1.stat ./final1/build/compiler --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o /dev/shm/3743-final1.o
    echo "sqlite3 instructions $(grep -v '^#' /dev/shm/3743-final1.stat | awk -F, 'NF > 3 {print $1}')"
done
kit=$PWD/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
for g in "" "-g"; do
    for unit in "${rad_units[@]}" zydis_only; do
        name=$(basename $unit)
        for c in grow4 final1; do
            ( cd "$kit/raddebugger/build" && BUSTER_TEST_TAPE_BAILS=/dev/shm/3743-final1-$c.bails ~/buster-fast-bench/exclusive.sh taskset -c 2 ~/buster-fast-bench/3743-claude-rad/$c/build/compiler "${rad_flags[@]}" $g "../src/$unit.c" -o /dev/shm/3743-final1-$c.o > /dev/null 2>&1 )
        done
        same=$(cmp -s /dev/shm/3743-final1-grow4.o /dev/shm/3743-final1-final1.o && echo same || echo DIFFER)
        echo "$name ${g:-plain}: $same, bails main [$(cat /dev/shm/3743-final1-grow4.bails 2>/dev/null | head -c 100)] final [$(cat /dev/shm/3743-final1-final1.bails 2>/dev/null | head -c 100)]"
        rm -f /dev/shm/3743-final1-*.bails /dev/shm/3743-final1-*.o
    done
    for c in grow4 final1; do
        BUSTER_TEST_TAPE_BAILS=/dev/shm/3743-final1-$c.bails ~/buster-fast-bench/exclusive.sh taskset -c 2 ./$c/build/compiler --tape -c $g -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o /dev/shm/3743-final1-$c.o > /dev/null 2>&1
    done
    same=$(cmp -s /dev/shm/3743-final1-grow4.o /dev/shm/3743-final1-final1.o && echo same || echo DIFFER)
    echo "sqlite3 ${g:-plain}: $same, bails main [$(cat /dev/shm/3743-final1-grow4.bails 2>/dev/null | head -c 100)] final [$(cat /dev/shm/3743-final1-final1.bails 2>/dev/null | head -c 100)]"
    rm -f /dev/shm/3743-final1-*.bails /dev/shm/3743-final1-*.o
done
rm -f /dev/shm/3743-final1.stat /dev/shm/3743-final1.o
echo done
} > measure-final1.log 2>&1
