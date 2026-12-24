#!/bin/bash
cd ~/buster-fast-bench/auld-claude; clang -O2 -Wall -o bin/linkbench linkbench.c || exit 1; python3 lists.py $PWD || exit 1
export EXCLUSIVE_OWNER=claude-auld EXCLUSIVE_TITLE="Linker: auld against buster-ld (#5841)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5841
run() { ~/buster-fast-bench/exclusive.sh timeout -k 5 115 ./hold.sh "$@" > log.$1.$2.$3.$4 2>&1 < /dev/null; echo "$* exit $?"; }
all="hello_pie hello_static sqlite_o sqlite_g synth_o synth_g synthcpp_o synthcpp_g auld_o"
for i in $all; do run check $i 1 -; done
for h in 1 2; do for i in $all; do run time $i $h warm 25; done; done
for i in $all; do run time $i 1 fresh 15; done
echo finished
