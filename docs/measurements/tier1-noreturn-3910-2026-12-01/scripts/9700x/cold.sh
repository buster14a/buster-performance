#!/usr/bin/env bash
# cold.sh: the second campaign (#3910's cold placement): base, head and cold in Lua's 33 padded orders, 5 rounds,
# Lua alone; the first campaign's runs kept in runs-1/. Then head and cold each against base.
. $(dirname $0)/common.sh
cd $W || exit 1
[ -d runs-1 ] || cp -a runs runs-1
[ -f checks-1.txt ] || cp checks.txt checks-1.txt
export REVS="base head cold" PROGRAMS=lua
step() { echo "$(date -u +%FT%TZ) $1 start" >> chain.log; ./$1 && echo "$(date -u +%FT%TZ) $1 done" >> chain.log || { echo "$(date -u +%FT%TZ) $1 FAILED" >> chain.log; exit 1; }; }
step setup.sh
step link.sh
step time.sh
for t in head cold; do awk -v t=$t '$4 == "base" || $4 == t { if ($4 == t) $4 = "head"; print }' runs/runs.txt | ./analyze > analysis-cold-$t.txt 2>&1; done
echo "$(date -u +%FT%TZ) cold chain done" >> chain.log
