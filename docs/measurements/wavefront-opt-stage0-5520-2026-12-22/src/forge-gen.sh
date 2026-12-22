#!/bin/bash
# gen.sh FORGE_CHECKOUT FORGE_BINARY WF_OPT WF_CC: Forge's 16 kernels from its IR, clang -O2 and buster-wf-opt, linked with harness.c.
# The C reference is Forge's own (4182f6b, Apache-2.0), with the two loops that overflow int64_t at the timed sizes made unsigned.
set -e; F=$1/benchmarks/broad; $2 compile $F/kernels.fir --format=elf -O2 -o forge.o; $2 compile $F/kernels.fir --format=elf -O3 -o forge3.o
sed -E 's/int64_t a=0,b=1;/uint64_t a=0,b=1;/; s/\{ int64_t s=a\+b;/{ uint64_t s=a+b;/; s/int64_t a=1,b=2,c=3,d=1;/uint64_t a=1,b=2,c=3,d=1;/; s/\{ int64_t next=/{ uint64_t next=/' $F/reference.c > ref.c
[ "$(diff $F/reference.c ref.c | grep -c '^>')" = 4 ] || { echo "the reference changed"; exit 1; }
sed 's/llvm_/ours_/g' ref.c > ours.c; sed 's/llvm_/base_/g' ref.c > base.c; sed 's/llvm_/cl3_/g' ref.c > cl3.c
clang -O2 -c ref.c -o llvm.o; clang -O3 -c cl3.c -o cl3.o; $3 -w -O2 --opt-strict -c ours.c -o ours.o; $4 -w -c base.c -o base.o
clang -O2 -c harness.c -o harness.o; clang -no-pie harness.o forge.o llvm.o cl3.o ours.o base.o -lm -o broad; size forge.o llvm.o ours.o | awk '{print $1,$6}'
