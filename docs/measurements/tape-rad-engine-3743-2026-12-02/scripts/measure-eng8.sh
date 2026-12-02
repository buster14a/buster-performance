#!/usr/bin/env bash
# eng8, the change as it goes to review: eng7 with object-like expansions kept at their second use only where the body
# invokes a function-like macro and none of the macro's kept expansions has been copied at a later use. Eight
# placements against main (dname0); its first commit alone (c1b: no object-like expansions kept later) against eng8;
# the X-list units' counters; sqlite3.c's instructions as the 9700X's gate counts them. After measure-eng7.sh.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-eng7.log 2>/dev/null; do sleep 20; done
for t in eng8 c1b; do git -C repo worktree add --detach ../$t 962a5c53f >/dev/null 2>&1; done
git -C eng8 apply "$PWD"/eng8-src.patch && git -C eng8 diff --stat | tail -1
git -C c1b apply "$PWD"/c1b-src.patch && git -C c1b diff --stat | tail -1
./bp-build.sh eng8; tail -1 build-eng8.log
./bp-shifts.sh eng8; tail -1 shifts-eng8.log
./bp-shifts.sh c1b; tail -1 shifts-c1b.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("main@$s=shifts-dname0/compiler-$s" "eng8@$s=shifts-eng8/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-whole8 5 "${args[@]}"
python3 ab-sweep.py sweep-whole8/runs.tsv > sweep-whole8/summary.txt 2>&1; tail -2 sweep-whole8/summary.txt
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("c1b@$s=shifts-c1b/compiler-$s" "eng8@$s=shifts-eng8/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-c1b 5 "${args[@]}"
python3 ab-sweep.py sweep-c1b/runs.tsv > sweep-c1b/summary.txt 2>&1; tail -2 sweep-c1b/summary.txt
cd xlist
for f in xl-plain xl-paste xl-str xlist; do
    for c in dname0 eng8; do
        ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -r 40 -e cycles:u,instructions:u,branch-misses:u -o perf-$c-$f.txt ../$c/build/compiler --tape -c -w -O0 $f.c -o /dev/shm/3743-xl-$c.o
        echo "$c $f $(grep -E 'cycles:u|instructions:u|branch-misses' perf-$c-$f.txt | cut -d, -f1 | tr '\n' ' ')"
    done
    cmp /dev/shm/3743-xl-dname0.o /dev/shm/3743-xl-eng8.o && echo "$f objects SAME"
done
rm -f /dev/shm/3743-xl-*.o
cd ..
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
( cd eng8 && ~/buster-fast-bench/exclusive.sh taskset -c 2 ./build/compiler measure-compile --runs 3 --instructions-baseline ../dname0/tools/ci/compile-instructions-tape.txt -- \
    --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" | grep -E "^instructions: the default" )
echo done
} > measure-eng8.log 2>&1
