#!/bin/bash
# buster#3820: the functions an empty unit's -c runs by the tape path (start-trace), from a9acc98e's Release build.
set -e
T=/tmp/3820-claude-g1
W=$HOME/buster-fast-bench/3820-claude-g1
B=$T/switch-tree/build/compiler
mkdir -p $T/trace
cd $T/trace
rm -f empty-c.txt
$B start-trace empty-c.txt $B -c $W/empty.c -o $T/trace/e.o
readelf -sW $B > symbols.txt
wc -l empty-c.txt
echo done
