#!/usr/bin/env bash
# all3.sh resumed after raddbg needed the freetype2 and libpng16 include directories (main now refuses a missing include).
set -u
DIR=~/buster-fast-bench/5331-claude
cd "$DIR"; S=res3/status
scripts/lock.sh timeout -k 5 300 scripts/objs.sh > res3/objs.log 2>&1; echo "objs $?" >> $S
for c in raddbg lua musl; do
  case $c in raddbg) r=25;; lua) r=41;; musl) r=25;; esac
  for pad in 0 1040 2096; do
    scripts/lock.sh timeout -k 5 500 scripts/pair.sh $c $pad $r > res3/pair_${c}_p${pad}.log 2>&1; echo "pair $c $pad $?" >> $S
    mv res/raw_${c}_p${pad}.txt res3/ 2>/dev/null
  done
  scripts/lock.sh timeout -k 5 300 scripts/ucount.sh $c > res3/ucount_$c.log 2>&1; echo "ucount $c $?" >> $S
done
for c in sqlite raddbg; do
  scripts/lock.sh timeout -k 5 300 scripts/stages.sh $c > res3/stages_$c.log 2>&1; echo "stages $c $?" >> $S
done
echo done >> $S
