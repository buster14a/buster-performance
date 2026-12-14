#!/bin/bash
# census.sh: why the tape path and the direct path leave Lua's and musl's units: each unit of the comparison's lists
# compiled once with --tape and the two logs of reasons (BUSTER_TEST_TAPE_BAILS, BUSTER_TEST_DIRECT_BAILS). One hold;
# no timing is read.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
CMP=~/buster-fast-bench/compare-claude-hlhm2c
T=/tmp/3743-small; rm -rf $T; mkdir -p $T/lua $T/musl $T/sqlite
for c in sqlite lua musl; do
  rm -f bails-tape-$c.txt bails-direct-$c.txt
  ( cd $T/$c && while read -r line; do BUSTER_TEST_TAPE_BAILS=$W/bails-tape-$c.txt BUSTER_TEST_DIRECT_BAILS=$W/bails-direct-$c.txt $line; done < $CMP/lists/$c.buster-tape ) > census-$c.out 2>&1
  touch bails-tape-$c.txt bails-direct-$c.txt
  echo "== $c: $(wc -l < $CMP/lists/$c.buster-tape) units; the tape path leaves $(wc -l < bails-tape-$c.txt), the direct path then leaves $(wc -l < bails-direct-$c.txt)"
  echo "-- the tape path's reasons"; cut -f1 bails-tape-$c.txt | sort | uniq -c | sort -rn | head -60
  echo "-- the direct path's reasons"; cut -f1 bails-direct-$c.txt | sort | uniq -c | sort -rn | head -40
done
rm -rf $T
