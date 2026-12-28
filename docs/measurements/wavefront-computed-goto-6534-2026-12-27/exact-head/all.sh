#!/bin/bash
cd ~/buster-fast-bench/6609-claude; L="arithmetic calls closures strings tables"; G=https://github.com/buster14a/buster/pull/6609; R=https://github.com/buster14a/buster/pull/6611
t(){ bash turn.sh "$@"; sleep 20; }
t goto-a $G "base head" "0 3 6 1" 25 $L
t rad-a $R "base unit" "0 3 6 1" 25 rad
t goto-b $G "base head" "2 4 5 7" 25 $L
t rad-b $R "base unit" "2 4 5 7" 25 rad
t link-0 $R "base unit" "0 3" 25 link
t link-6 $R "base unit" "6" 25 link
for i in 0 1 2 3; do t rand-$i $G "base head" "$(seq -s ' ' $((100+12*i)) $((111+12*i)))" 7 $L; done
echo ALL >> logs/all
