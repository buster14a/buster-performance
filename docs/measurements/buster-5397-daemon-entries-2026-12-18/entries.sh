#!/bin/bash
# 5397 follow-up: the daemon's memory per cached link, and a 220-executable sweep with 16 and 256 entries.
set -u
W=$HOME/buster-fast-bench/5397-claude
C=$HOME/buster-fast-bench/census-5253-5255-5292/work
LD=$W/ld-head
O=/dev/shm/5397e
rm -rf $O; mkdir -p $O
cd $W || exit 1
rss() { awk '/^Rss:/{r=$2} /^Anonymous:/{a=$2} END{print r, a}' /proc/$1/smaps_rollup; }
start() { rm -f $O/s; $LD --daemon --socket $O/s "$@" >/dev/null 2>&1 & DP=$!; for i in $(seq 200); do [ -S $O/s ] && break; sleep 0.02; done; }
stop() { $LD --stop --socket $O/s >/dev/null 2>&1; wait $DP; }
echo "== memory: program k rss_kB anon_kB"
for prog in empty_c sqlite3_shell lua33 raddbg; do
  start --entries 64
  echo "$prog 0 $(rss $DP)"
  for k in $(seq 8); do
    sed -e "s#^$C/exe/bld_stock/.*#$O/$prog.$k#" $C/rsp/${prog}_stock.rsp > $O/$prog.$k.rsp
    $LD --socket $O/s @$O/$prog.$k.rsp >/dev/null 2>&1 || echo "FAIL $prog $k"
    echo "$prog $k $(rss $DP)"
  done
  stop
  rm -f $O/$prog.*
done
echo "== sweep: entries pass ms"
for k in $(seq 220); do sed -e "s#^$C/exe/bld_stock/.*#$O/e.$k#" $C/rsp/empty_c_stock.rsp > $O/e.$k.rsp; done
for n in 16 256 16 256; do
  start --entries $n
  for pass in 1 2 3; do
    t0=$(date +%s%N)
    for k in $(seq 220); do $LD --socket $O/s @$O/e.$k.rsp >/dev/null 2>&1 || echo "FAIL e $k"; done
    t1=$(date +%s%N)
    echo "sweep $n $pass $(( (t1 - t0) / 1000 )) us rss $(rss $DP)"
  done
  stop
done
rm -rf $O
