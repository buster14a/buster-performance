#!/usr/bin/env bash
# lex1 (main 539c558f8 with the lexer's name lookups and number conversion in functions of their own, hexadecimal ints
# converted inline) against m539 (main 539c558f8): eight placements, RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../m539 539c558f8 >/dev/null 2>&1
git -C repo worktree add --detach ../lex1 539c558f8 >/dev/null 2>&1
git -C lex1 apply "$PWD"/zyd/lex1-src.patch && git -C lex1 diff --stat | tail -1
[ -x m539/build/compiler ] || { ./bp-build.sh m539; tail -1 build-m539.log; }
./bp-build.sh lex1; tail -1 build-lex1.log
[ -d shifts-m539 ] || { ./bp-shifts.sh m539; tail -1 shifts-m539.log; }
./bp-shifts.sh lex1; tail -1 shifts-lex1.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("m539@$s=shifts-m539/compiler-$s" "lex1@$s=shifts-lex1/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-lex1 5 "${args[@]}"
python3 ab-sweep.py sweep-lex1/runs.tsv > sweep-lex1/summary.txt 2>&1; tail -3 sweep-lex1/summary.txt
echo done
} > measure-lex1.log 2>&1
