#!/usr/bin/env bash
# eng5: eng4 with object-like expansions kept from their second use until one of the macro's kept expansions has been
# copied at a later use (no size threshold). Sweeps of eight placements: eng5 against eng3, then against main
# (dname0, main's sources); sqlite3.c's instructions as the 9700X's gate counts them.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../eng5 962a5c53f >/dev/null 2>&1
git -C eng5 apply "$PWD"/eng5-src.patch && git -C eng5 diff --stat | tail -1
./bp-build.sh eng5; tail -1 build-eng5.log
./bp-shifts.sh eng5; tail -1 shifts-eng5.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("eng3@$s=shifts-eng3/compiler-$s" "eng5@$s=shifts-eng5/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-eng5 5 "${args[@]}"
python3 ab-sweep.py sweep-eng5/runs.tsv > sweep-eng5/summary.txt 2>&1; tail -2 sweep-eng5/summary.txt
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("main@$s=shifts-dname0/compiler-$s" "eng5@$s=shifts-eng5/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-whole5 5 "${args[@]}"
python3 ab-sweep.py sweep-whole5/runs.tsv > sweep-whole5/summary.txt 2>&1; tail -2 sweep-whole5/summary.txt
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
for t in dname0 eng5; do
    echo "== $t"
    ( cd $t && ~/buster-fast-bench/exclusive.sh taskset -c 2 ./build/compiler measure-compile --runs 3 --instructions-baseline ../dname0/tools/ci/compile-instructions-tape.txt -- \
        --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" | grep -E "^instructions: the default"; echo "status $?" )
done
echo done
} > measure-eng5.log 2>&1
