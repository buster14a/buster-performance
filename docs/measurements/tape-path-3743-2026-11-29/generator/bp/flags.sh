#!/bin/bash
# flags.sh: the generator alone (gen's src/, the r4 sources) built at other optimization settings, each measured as
# run.sh's counters step: does smaller code run in fewer cycles?
G=~/buster-fast-bench/3743-claude/gen
cd $G
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
base="-g -march=znver5 -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function"
variant()
{
    name=$1; shift
    ./lock.sh "flags build $name" $clang $base "$@" gen_main.c -o bin/gen-$name > results/flags-$name-build.log 2>&1 || { echo "$name: build failed"; return; }
    ./lock.sh "flags counters $name" taskset -c 2 bin/gen-$name sqlite3.i -o /dev/shm/3743-gen-flags.o --repeat 31 --counters > results/flags-$name.log 2>&1
    echo "$name ($*): $(size -A bin/gen-$name | awk '$1 == ".text" {print $2}') bytes of .text; $(grep -E '^median' results/flags-$name.log | tr '\n' ' ')" >> results/flags.txt
}
: > results/flags.txt
variant Os -Os
variant O2 -O2
variant O3-noinline-cold -O3 -mllvm -inline-threshold=100
variant O3-split -O3 -fsplit-machine-functions
rm -f /dev/shm/3743-gen-flags.o
touch results/flags.done
