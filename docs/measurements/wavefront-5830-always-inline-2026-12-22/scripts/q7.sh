#!/bin/bash
cd ~/buster-fast-bench/5830-claude-2; export EXCLUSIVE_OWNER=claude-5830 EXCLUSIVE_TITLE="Wavefront: always_inline (#5830), final 1% gate" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6085
X=~/buster-fast-bench/exclusive.sh; : > done7.txt; P1="0 528 1056 1584"; P2="2112 2640 3168 3696"
run(){ out=$1; shift; $X timeout -k 3 117 "$@" > $out.log 2>&1; echo "$out exit $?" >> done7.txt; }
run h-radbin ./bal.sh radbin 13 $P1 $P2
run h-lnk ./bal.sh lnk 13 $P1 $P2
run h-raddbga ./bal.sh raddbg 9 $P1
run h-raddbgb ./bal.sh raddbg 9 $P2
run h-sqlite ./bal.sh sqlite 17 $P1 $P2
run h-shell ./bal.sh shell 17 $P1 $P2
run h-lua ./bal.sh lua 17 $P1 $P2
run h-musla ./bal.sh musl 9 $P1
run h-muslb ./bal.sh musl 9 $P2
echo ALL >> done7.txt
