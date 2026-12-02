#!/usr/bin/env bash
# eng4: eng3 with the engine's plans made at a macro's second use in an epoch, object-like expansions kept from the
# second use only for bodies of 32 tokens or more, and # in plans only where the engine reads a list (and the new
# test-tape program). Sweeps of eight placements: eng4 against eng3, then against main (dname0, main's sources); the
# X-list units' counters; sqlite3.c's instructions as the 9700X's gate counts them.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../eng4 962a5c53f >/dev/null 2>&1
git -C eng4 apply "$PWD"/eng4-src.patch && git -C eng4 diff --stat | tail -1
./bp-build.sh eng4; tail -1 build-eng4.log
./bp-shifts.sh eng4; tail -1 shifts-eng4.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("eng3@$s=shifts-eng3/compiler-$s" "eng4@$s=shifts-eng4/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-eng4 5 "${args[@]}"
python3 ab-sweep.py sweep-eng4/runs.tsv > sweep-eng4/summary.txt 2>&1; tail -2 sweep-eng4/summary.txt
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("main@$s=shifts-dname0/compiler-$s" "eng4@$s=shifts-eng4/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-whole4 5 "${args[@]}"
python3 ab-sweep.py sweep-whole4/runs.tsv > sweep-whole4/summary.txt 2>&1; tail -2 sweep-whole4/summary.txt
cd xlist
for f in xl-plain xl-paste xl-str xlist; do
    for c in dname0 eng4; do
        ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -r 40 -e cycles:u,instructions:u,branch-misses:u -o perf-$c-$f.txt ../$c/build/compiler --tape -c -w -O0 $f.c -o /dev/shm/3743-xl-$c.o
        echo "$c $f $(grep -E 'cycles:u|instructions:u|branch-misses' perf-$c-$f.txt | cut -d, -f1 | tr '\n' ' ')"
    done
    cmp /dev/shm/3743-xl-dname0.o /dev/shm/3743-xl-eng4.o && echo "$f objects SAME"
done
rm -f /dev/shm/3743-xl-*.o
cd ..
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
for t in dname0 eng4; do
    echo "== $t"
    ( cd $t && ~/buster-fast-bench/exclusive.sh taskset -c 2 ./build/compiler measure-compile --runs 3 --instructions-baseline ../dname0/tools/ci/compile-instructions-tape.txt -- \
        --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" | grep -E "^instructions|median|count"; echo "status $?" )
done
echo done
} > measure-eng4.log 2>&1
