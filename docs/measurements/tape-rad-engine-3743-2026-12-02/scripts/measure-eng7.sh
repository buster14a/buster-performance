#!/usr/bin/env bash
# eng7: eng6 with the engine's fast steps behind one test (frame, trial, plan, directive) and the plans called only
# where the top list's first token is a name before a parenthesis. Eight placements against eng6, then against
# main (dname0); sqlite3.c's instructions as the 9700X's gate counts them. After measure-c1.sh's last line.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-c1.log 2>/dev/null; do sleep 20; done
until grep -qx "done" measure-eng6.log 2>/dev/null; do sleep 20; done
git -C repo worktree add --detach ../eng7 962a5c53f >/dev/null 2>&1
git -C eng7 apply "$PWD"/eng7-src.patch && git -C eng7 diff --stat | tail -1
./bp-build.sh eng7; tail -1 build-eng7.log
./bp-shifts.sh eng7; tail -1 shifts-eng7.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("eng6@$s=shifts-eng6/compiler-$s" "eng7@$s=shifts-eng7/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-eng7 5 "${args[@]}"
python3 ab-sweep.py sweep-eng7/runs.tsv > sweep-eng7/summary.txt 2>&1; tail -2 sweep-eng7/summary.txt
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("main@$s=shifts-dname0/compiler-$s" "eng7@$s=shifts-eng7/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-whole7 5 "${args[@]}"
python3 ab-sweep.py sweep-whole7/runs.tsv > sweep-whole7/summary.txt 2>&1; tail -2 sweep-whole7/summary.txt
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
( cd eng7 && ~/buster-fast-bench/exclusive.sh taskset -c 2 ./build/compiler measure-compile --runs 3 --instructions-baseline ../dname0/tools/ci/compile-instructions-tape.txt -- \
    --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" | grep -E "^instructions: the default" )
echo done
} > measure-eng7.log 2>&1
