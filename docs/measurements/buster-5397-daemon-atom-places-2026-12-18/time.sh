#!/bin/bash
# 5397 timing: plain whole-process links (base vs head, interleaved, Williams-ish alternation) and daemon edit latency.
set -u
W=$HOME/buster-fast-bench/5397-claude
C=$HOME/buster-fast-bench/census-5253-5255-5292/work
cd $W || exit 1
for f in sqlite3 shell raddbg radbin lnk; do cp $C/obj_stock/$f.o obj/$f.o; done
mkdir -p /dev/shm/5397
for prog in sqlite3_shell raddbg; do for ld in base head; do
  sed -e "s#$C/obj_stock/#$W/obj/#g" -e "s#^$C/exe/bld_stock/.*#/dev/shm/5397/$prog.$ld#" $C/rsp/${prog}_stock.rsp > $W/t.$prog.$ld.rsp
done; done
now() { date +%s%N; }
echo "== plain links, ns per link"
for prog in sqlite3_shell raddbg; do
  for ld in base head; do ./ld-$ld @$W/t.$prog.$ld.rsp >/dev/null 2>&1 || echo "FAIL warm $ld $prog"; done
  for round in $(seq 15); do
    if [ $((round % 2)) = 0 ]; then order="base head"; else order="head base"; fi
    for ld in $order; do
      t0=$(now); ./ld-$ld @$W/t.$prog.$ld.rsp >/dev/null 2>&1; rc=$?; t1=$(now)
      echo "plain $prog $ld $rc $((t1 - t0))"
    done
  done
done
echo "== daemon edits, ns per client call"
for ld in base head; do
  for prog in sqlite3_shell raddbg; do
    for f in sqlite3 shell raddbg; do cp $C/obj_stock/$f.o obj/$f.o; done
    obj=obj/shell.o; pat="SQLite version"; [ $prog = raddbg ] && { obj=obj/raddbg.o; pat="raddbg"; }
    off=$(grep -obUaF "$pat" $obj | head -1 | cut -d: -f1)
    S=$W/tsock.$ld; rm -f $S
    ./ld-$ld --daemon --socket $S >/dev/null 2>&1 & DP=$!
    for i in $(seq 100); do [ -S $S ] && break; sleep 0.05; done
    ./ld-$ld --socket $S @$W/t.$prog.$ld.rsp >/dev/null 2>&1
    for e in $(seq 8); do
      ch=$(printf "\\x$(printf %x $((65 + e)))")
      printf "$ch" | dd of=$obj bs=1 seek=$off conv=notrunc status=none
      t0=$(now); ./ld-$ld --socket $S @$W/t.$prog.$ld.rsp >/dev/null 2>&1; rc=$?; t1=$(now)
      echo "edit $prog $ld $rc $((t1 - t0))"
    done
    ./ld-$ld --stop --socket $S >/dev/null 2>&1; wait $DP 2>/dev/null
  done
done
rm -rf /dev/shm/5397
