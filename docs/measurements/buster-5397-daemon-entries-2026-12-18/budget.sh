#!/bin/bash
set -u
W=$HOME/buster-fast-bench/5397-claude
C=$HOME/buster-fast-bench/census-5253-5255-5292/work
O=/dev/shm/5397b
rm -rf $O; mkdir -p $O
cd $W || exit 1
rss() { awk '/^Rss:/{r=$2} /^Anonymous:/{a=$2} END{print r, a}' /proc/$1/smaps_rollup; }
for ld in head budget; do
  LD=$W/ld-$ld
  start() { rm -f $O/s; $LD --daemon --socket $O/s "$@" >/dev/null 2>&1 & DP=$!; for i in $(seq 200); do [ -S $O/s ] && break; sleep 0.02; done; }
  stop() { $LD --stop --socket $O/s >/dev/null 2>&1; wait $DP; }
  for k in $(seq 220); do sed -e "s#^$C/exe/bld_stock/.*#$O/e.$k#" $C/rsp/empty_c_stock.rsp > $O/e.$k.rsp; done
  start
  for pass in 1 2 3; do
    t0=$(date +%s%N)
    for k in $(seq 220); do $LD --socket $O/s @$O/e.$k.rsp >/dev/null 2>&1 || echo "FAIL e $k"; done
    t1=$(date +%s%N)
    echo "$ld sweep default pass $pass $(( (t1 - t0) / 1000 )) us rss $(rss $DP)"
  done
  stop
  rm -f $O/e.*
  for k in $(seq 300); do sed -e "s#^$C/exe/bld_stock/.*#$O/q.$k#" $C/rsp/sqlite3_shell_stock.rsp > $O/q.$k.rsp; done
  start
  for k in $(seq 300); do
    $LD --socket $O/s @$O/q.$k.rsp >/dev/null 2>&1 || echo "FAIL q $k"
    rm -f $O/q.$k
    [ $((k % 50)) = 0 ] && echo "$ld sqlite3_shell distinct links $k rss $(rss $DP)"
  done
  t0=$(date +%s%N); for k in $(seq 251 300); do $LD --socket $O/s @$O/q.$k.rsp >/dev/null 2>&1 || echo "FAIL q $k"; done; t1=$(date +%s%N)
  echo "$ld sqlite3_shell last 50 again $(( (t1 - t0) / 1000 )) us"
  stop
  rm -f $O/q.*
done
rm -rf $O
