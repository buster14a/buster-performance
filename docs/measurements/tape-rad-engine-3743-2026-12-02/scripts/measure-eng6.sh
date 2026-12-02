#!/usr/bin/env bash
# eng6: eng5 with spent lists left before the inert runs and the plans (so that an X-macro list's next entry reaches
# the plans after the engine expanded one). Sweeps of eight placements: eng6 against eng3, then against main
# (dname0, main's sources); sqlite3.c's instructions as the 9700X's gate counts them.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -q "^done" measure-eng5.log 2>/dev/null; do sleep 20; done
git -C repo worktree add --detach ../eng6 962a5c53f >/dev/null 2>&1
git -C eng6 apply "$PWD"/eng6-src.patch && git -C eng6 diff --stat | tail -1
./bp-build.sh eng6; tail -1 build-eng6.log
./bp-shifts.sh eng6; tail -1 shifts-eng6.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("eng3@$s=shifts-eng3/compiler-$s" "eng6@$s=shifts-eng6/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-eng6 5 "${args[@]}"
python3 ab-sweep.py sweep-eng6/runs.tsv > sweep-eng6/summary.txt 2>&1; tail -2 sweep-eng6/summary.txt
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("main@$s=shifts-dname0/compiler-$s" "eng6@$s=shifts-eng6/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-whole5 5 "${args[@]}"
python3 ab-sweep.py sweep-whole5/runs.tsv > sweep-whole5/summary.txt 2>&1; tail -2 sweep-whole5/summary.txt
cd xlist
for f in xl-plain xl-paste xl-str xlist; do
    for c in dname0 eng6; do
        ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -r 40 -e cycles:u,instructions:u,branch-misses:u -o perf-$c-$f.txt ../$c/build/compiler --tape -c -w -O0 $f.c -o /dev/shm/3743-xl-$c.o
        echo "$c $f $(grep -E 'cycles:u|instructions:u|branch-misses' perf-$c-$f.txt | cut -d, -f1 | tr '\n' ' ')"
    done
    cmp /dev/shm/3743-xl-dname0.o /dev/shm/3743-xl-eng6.o && echo "$f objects SAME"
done
rm -f /dev/shm/3743-xl-*.o
cd ..
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
for t in dname0 eng6; do
    echo "== $t"
    ( cd $t && ~/buster-fast-bench/exclusive.sh taskset -c 2 ./build/compiler measure-compile --runs 3 --instructions-baseline ../dname0/tools/ci/compile-instructions-tape.txt -- \
        --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" | grep -E "^instructions: the default"; echo "status $?" )
done
echo done
} > measure-eng6.log 2>&1
