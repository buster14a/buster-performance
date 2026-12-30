#!/bin/bash
# bv3opt.sh TREE OUT: buster-opt for x86-64-v3 with symbols, for callgrind
cd $1 || exit 1; mkdir -p $2; mapfile -d '' -t f < <(BUSTER_HOST_ARCH=v3 ./build.sh print-host-flags)
clang -gline-tables-only -gdwarf-4 ${BV3_FLAGS:-} "${f[@]}" -O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -fno-pie -Isrc -S src/buster/app/opt.c -o $2/opt.s 2>&1 | grep -E "error" | head
python3 /tmp/claude-0/s/848741719886/scratchpad/c5/vm.py $2/opt.s; clang "${f[@]}" -c $2/opt.s -o $2/opt.o && clang $2/opt.o -o $2/buster-opt -no-pie; rm -f $2/opt.s $2/opt.o
