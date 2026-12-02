#!/usr/bin/env bash
# The pull request's commits (main d1b96d917, #3953's merge, and r17final.patch: rounds 15-17): built; sqlite3.c's tape
# instructions, three compiles on CPU 2 and CI's own step; and every RAD unit, Zydis alone and sqlite3.c, plain and -g,
# compiled by main's front (lcfinal, #3953's tree) and this one, objects compared, none leaving the path.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo fetch -q origin main
git -C repo worktree add --detach ../r17final d1b96d917 >/dev/null 2>&1
git -C r17final log --oneline -1
git -C r17final apply "$PWD"/zyd/r17final.patch && git -C r17final diff --stat | tail -1
./bp-build.sh r17final; tail -1 build-r17final.log
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
for i in 1 2 3; do
    ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -e instructions:u -o /dev/shm/3743-r17.stat ./r17final/build/compiler --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o /dev/shm/3743-r17.o
    echo "sqlite3 instructions $(grep -v '^#' /dev/shm/3743-r17.stat | awk -F, 'NF > 3 {print $1}')"
done
( cd r17final && ~/buster-fast-bench/exclusive.sh taskset -c 2 ./build/compiler measure-compile --runs 3 --instructions-baseline tools/ci/compile-instructions-tape.txt -- \
    --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" 2>&1 | tail -4 )
kit=$PWD/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
for g in "" "-g"; do
    for unit in "${rad_units[@]}" zydis_only; do
        name=$(basename $unit)
        for c in lcfinal r17final; do
            ( cd "$kit/raddebugger/build" && BUSTER_TEST_TAPE_BAILS=/dev/shm/3743-r17-$c.bails ~/buster-fast-bench/exclusive.sh taskset -c 2 ~/buster-fast-bench/3743-claude-rad/$c/build/compiler "${rad_flags[@]}" $g "../src/$unit.c" -o /dev/shm/3743-r17-$c.o > /dev/null 2>&1 )
        done
        same=$(cmp -s /dev/shm/3743-r17-lcfinal.o /dev/shm/3743-r17-r17final.o && echo same || echo DIFFER)
        echo "$name ${g:-plain}: $same, bails main [$(cat /dev/shm/3743-r17-lcfinal.bails 2>/dev/null | head -c 100)] final [$(cat /dev/shm/3743-r17-r17final.bails 2>/dev/null | head -c 100)]"
        rm -f /dev/shm/3743-r17-*.bails /dev/shm/3743-r17-*.o
    done
    for c in lcfinal r17final; do
        BUSTER_TEST_TAPE_BAILS=/dev/shm/3743-r17-$c.bails ~/buster-fast-bench/exclusive.sh taskset -c 2 ./$c/build/compiler --tape -c $g -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o /dev/shm/3743-r17-$c.o > /dev/null 2>&1
    done
    same=$(cmp -s /dev/shm/3743-r17-lcfinal.o /dev/shm/3743-r17-r17final.o && echo same || echo DIFFER)
    echo "sqlite3 ${g:-plain}: $same, bails main [$(cat /dev/shm/3743-r17-lcfinal.bails 2>/dev/null | head -c 100)] final [$(cat /dev/shm/3743-r17-r17final.bails 2>/dev/null | head -c 100)]"
    rm -f /dev/shm/3743-r17-*.bails /dev/shm/3743-r17-*.o
done
rm -f /dev/shm/3743-r17.stat /dev/shm/3743-r17.o
echo done
} > measure-r17final.log 2>&1
