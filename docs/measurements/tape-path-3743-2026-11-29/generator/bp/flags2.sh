#!/bin/bash
# flags2.sh: as flags.sh, for -Oz (the smallest code: a third of the simulated instruction cache misses, a third more
# instructions) and -O1.
G=~/buster-fast-bench/3743-claude/gen
cd $G
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
base="-g -march=znver5 -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function"
variant()
{
    name=$1; shift
    ./lock.sh "flags build $name" $clang $base "$@" gen_main.c -o bin/gen-$name > results/flags-$name-build.log 2>&1 || { echo "$name: build failed"; return; }
    ./lock.sh "flags counters $name" taskset -c 2 bin/gen-$name sqlite3.i -o /dev/shm/3743-gen-flags.o --repeat 31 --counters > results/flags-$name.log 2>&1
    echo "$name ($*): $(size -A bin/gen-$name | awk '$1 == ".text" {print $2}') bytes of .text; $(grep -E '^median' results/flags-$name.log | tr '\n' ' ')" >> results/flags2.txt
    ./lock.sh "flags events $name" perf stat -x, -e cycles:u,ex_ret_brn_misp:u,ic_cache_fill_l2:u,op_cache_hit_miss.op_cache_miss:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_src_op_disp.x86_decoder:u taskset -c 2 bin/gen-$name sqlite3.i --repeat 100 --quiet 2>&1 | grep -E "^[0-9]" | awk -F, '{printf "%s %.0f; ", $3, $1 / 100}' >> results/flags2.txt
    echo >> results/flags2.txt
}
: > results/flags2.txt
variant Oz -Oz
variant O1 -O1
rm -f /dev/shm/3743-gen-flags.o
touch results/flags2.done
