#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# bash mixed.sh BUSTER_OPT WF_OBJCHECK BUSTER_OPT_SAN BUSTER_ROOT
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
here=$PWD
cd "$tmp"
python3 "$here/mixed.py"
for flag in -foptimize-sibling-calls -fno-optimize-sibling-calls; do
    echo "$flag"
    "$1" -std=gnu17 -O2 --opt-strict --opt-verify "$flag" -c wrappers.c -o w.o
    "$2" w.o
    objdump -dr --no-show-raw-insn w.o | awk '/\tjmp /{++j} /\tcall /{++c} END {print "jmps",j+0,"calls",c+0}'
    for ref in clang gcc; do
        [ -e "$ref.o" ] || "$ref" -w -O2 -c targets.c -o "$ref.o"
        "$ref" -no-pie "$ref.o" w.o -o test
        echo "$ref caller and targets"
        ./test
    done
done
export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
export UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1
for source in wrappers.c "$here"/sibling_flash_*.c "$here/probe.c" "$4/src/samples/compiler/opt/exec/tail.c"; do
    echo "ASan + UBSan compiler on ${source##*/}"
    "$3" -std=gnu17 -O2 --opt-strict --opt-verify -c "$source" -o san.o
    "$1" -std=gnu17 -O2 --opt-strict --opt-verify -c "$source" -o opt.o
    cmp opt.o san.o
    "$2" opt.o
done
objdump -dr --no-show-raw-insn opt.o | sed -n '/<odd>:/,/<main>:/p' > "$here/tail.asm"
clang -no-pie opt.o -o test
ulimit -Ss 256
echo "tail.c with 256 KiB stack"
./test
