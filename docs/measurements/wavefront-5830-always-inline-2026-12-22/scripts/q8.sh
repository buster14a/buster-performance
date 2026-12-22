#!/bin/bash
cd ~/buster-fast-bench/5830-claude-2; export EXCLUSIVE_OWNER=claude-5830 EXCLUSIVE_TITLE="Wavefront: always_inline (#5830), final 1% gate" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6085
X=~/buster-fast-bench/exclusive.sh; : > done8.txt; P1="0 528 1056 1584"; P2="2112 2640 3168 3696"
run(){ out=$1; shift; $X timeout -k 3 117 "$@" > $out.log 2>&1; echo "$out exit $?" >> done8.txt; }
run i-radbin ./bal8.sh radbin 13 $P1 $P2
run i-lnk ./bal8.sh lnk 13 $P1 $P2
run i-raddbga ./bal8.sh raddbg 9 $P1
run i-raddbgb ./bal8.sh raddbg 9 $P2
run i-sqlite ./bal8.sh sqlite 17 $P1 $P2
run i-shell ./bal8.sh shell 17 $P1 $P2
run i-lua ./bal8.sh lua 17 $P1 $P2
run i-musla ./bal8.sh musl 9 $P1
run i-muslb ./bal8.sh musl 9 $P2
echo ALL >> done8.txt
