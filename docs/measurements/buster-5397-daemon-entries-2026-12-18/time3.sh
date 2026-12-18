#!/bin/bash
# 5397 timing: plain whole-process links (base vs head, interleaved, Williams-ish alternation) and daemon edit latency.
set -u
W=$HOME/buster-fast-bench/5397-claude
C=$HOME/buster-fast-bench/census-5253-5255-5292/work
cd $W || exit 1
for f in sqlite3 shell raddbg radbin lnk; do cp $C/obj_stock/$f.o obj/$f.o; done
mkdir -p /dev/shm/5397
for prog in sqlite3_shell raddbg; do for ld in head final2; do
  sed -e "s#$C/obj_stock/#$W/obj/#g" -e "s#^$C/exe/bld_stock/.*#/dev/shm/5397/$prog.$ld#" $C/rsp/${prog}_stock.rsp > $W/t.$prog.$ld.rsp
done; done
now() { date +%s%N; }
echo "== plain links, ns per link"
for prog in sqlite3_shell raddbg; do
  for ld in head final2; do ./ld-$ld @$W/t.$prog.$ld.rsp >/dev/null 2>&1 || echo "FAIL warm $ld $prog"; done
  for round in $(seq 41); do
    if [ $((round % 2)) = 0 ]; then order="head final2"; else order="final2 head"; fi
    for ld in $order; do
      t0=$(now); ./ld-$ld @$W/t.$prog.$ld.rsp >/dev/null 2>&1; rc=$?; t1=$(now)
      echo "plain $prog $ld $rc $((t1 - t0))"
    done
  done
done
rm -rf /dev/shm/5397
