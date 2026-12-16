#!/bin/bash
# usage: final.sh BASE CAND -> the record's measurements, one lock hold a row, raw output kept in out/final-CAND/
set -uo pipefail
D=~/buster-fast-bench/4961-session
B="$1"; N="$2"; O=$D/out/final-$N; mkdir -p $O
{
  echo "# cold cc compile, perf stat, 21 runs a placement, mean of three code placements (p0, p1040, p2096); cycles in millions"
  uname -r; date -u +%FT%TZ
  for s in radbin metagen lnk server rad sq sh lua musl lua_lstrlib; do
    $D/scripts/lock.sh "lazy static functions: final $s" $D/scripts/tot.sh "$B $N" $s 21 2>&1 | grep -E "^[a-z_]+ +($B|$N) "
  done
} | tee $O/cycles.txt
{
  echo "# exact user instructions of one batch run"
  $D/scripts/lock.sh "lazy static functions: final instruction counts" $D/scripts/ins1.sh "$B $N" musl 2>&1 | tail -2 | sed 's/^/musl /'
  $D/scripts/lock.sh "lazy static functions: final instruction counts" $D/scripts/ins1.sh "$B $N" lua 2>&1 | tail -2 | sed 's/^/lua /'
} | tee $O/instructions.txt
for s in radbin lnk rad; do
  $D/scripts/lock.sh "lazy static functions: final paired wall time $s" $D/scripts/pair.sh $B $N $s 2>&1 | tee $O/pair_$s.txt | grep -E "^-- |ratio|median|geomean" | head -12
done
