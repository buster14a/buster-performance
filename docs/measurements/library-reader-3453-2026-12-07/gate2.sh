#!/bin/bash
# gate2.sh NAME FIRST LAST OUT: #3453's gate of the libraries' one reader, lines FIRST to LAST of gate-plan.txt in one
# hold of the lock. A line is a count of reads and up to sixteen of the 9700X's 1,019 shared libraries of one size
# class (by exports and references: up to 8, 64, 512, 4,096 and more; 20,000, 4,000, 400, 50 and 5 reads). Each line's
# libraries are read that many times in a row, 21 times, by compiler-NAME's reader and by main's exact and vector
# paths (compiler-l0: main at 21d11ac55 with the --reads loop), a process each on CPU 2, cut off at 20 s.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
name=$1; first=$2; last=$3; out=$4
B="timeout 20 taskset -c 2"
sed -n "${first},${last}p" gate-plan.txt | while read -r reads libraries; do
    arguments=""
    for l in $libraries; do arguments="$arguments --library $l"; done
    echo "== head $reads"; $B ./compiler-$name benchmark-import --reads $reads $arguments; echo "exit $?"
    echo "== exact $reads"; $B ./compiler-l0 benchmark-import --reads $reads --exact $arguments; echo "exit $?"
    echo "== vector $reads"; $B ./compiler-l0 benchmark-import --reads $reads $arguments; echo "exit $?"
done >> $out 2>&1
