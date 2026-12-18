#!/bin/bash
set -u
W=$HOME/buster-fast-bench/5397-claude
C=$HOME/buster-fast-bench/census-5253-5255-5292/work
O=/dev/shm/5397h
rm -rf $O; mkdir -p $O
cd $W || exit 1
rss() { awk '/^Rss:/{r=$2} /^Anonymous:/{a=$2} END{print r, a}' /proc/$1/smaps_rollup; }
LD=$W/ld-budget512
start() { rm -f $O/s; $LD --daemon --socket $O/s "$@" >/dev/null 2>&1 & DP=$!; for i in $(seq 200); do [ -S $O/s ] && break; sleep 0.02; done; }
stop() { $LD --stop --socket $O/s >/dev/null 2>&1; wait $DP; }
for prog in empty_c sqlite3_shell raddbg; do
  n=220; [ $prog = raddbg ] && n=160
  for k in $(seq $n); do sed -e "s#^$C/exe/bld_stock/.*#$O/$prog.$k#" $C/rsp/${prog}_stock.rsp > $O/$prog.$k.rsp; done
  start
  for pass in 1 2; do
    t0=$(date +%s%N)
    for k in $(seq $n); do $LD --socket $O/s @$O/$prog.$k.rsp > $O/err 2>&1 || { echo "FAIL $prog $k"; [ -n "${shown:-}" ] || { shown=1; head -c 1500 $O/err; echo; grep -E "VmSize|VmRSS|Threads" /proc/$DP/status; echo "fds $(ls /proc/$DP/fd | wc -l) maps $(wc -l < /proc/$DP/maps)"; }; }; done
    t1=$(date +%s%N)
    echo "budget512 $prog $n distinct, pass $pass $(( (t1 - t0) / 1000 )) us rss $(rss $DP)"
  done
  t0=$(date +%s%N); for k in $(seq $((n - 19)) $n); do $LD --socket $O/s @$O/$prog.$k.rsp >/dev/null 2>&1; done; t1=$(date +%s%N)
  echo "budget512 $prog last 20 again $(( (t1 - t0) / 1000 )) us"
  stop
  rm -f $O/$prog.*
done
rm -rf $O
