#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Run in this directory with absolute paths: bash verify.sh BUSTER_OPT WF_OBJCHECK
set -euo pipefail
cc=$1
check=$2
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
ulimit -c 0
small_stack() (ulimit -Ss 256; "$@")
compile() { "$cc" -std=gnu17 -O2 --opt-strict --opt-verify "$@"; }
clang --version | head -1
gcc --version | head -1
sha256sum "$cc" "$check" | cut -d' ' -f1
for source in sibling_flash_*.c; do
    name=${source%.c}
    for ref in clang gcc; do
        "$ref" -std=c17 -O2 "$source" -o "$tmp/ref"
        small_stack "$tmp/ref" > "$tmp/$ref.out"
    done
    cmp "$tmp/clang.out" "$tmp/gcc.out"
    for flag in -finline -fno-inline; do
        obj="$tmp/$name$flag.o"
        compile "$flag" -c "$source" -o "$obj"
        clang -no-pie "$obj" -o "$tmp/program"
        small_stack "$tmp/program" > "$tmp/out"
        cmp "$tmp/clang.out" "$tmp/out"
        echo "$name $flag matches clang and gcc"
        cat "$tmp/out"
    done
    objdump -dr --no-show-raw-insn "$obj" | sed -n '/^Disassembly/,$p' > "$name.asm"
done

for flag in -finline -fno-inline -fno-optimize-sibling-calls; do
    echo "$flag"
    obj="$tmp/probe$flag.o"
    compile "$flag" -c probe.c -o "$obj"
    clang++ -O2 -fno-pie -no-pie probe.cpp "$obj" -o "$tmp/test"
    if test "$flag" = -fno-optimize-sibling-calls; then
        small_stack "$tmp/test" 1001 0
    else
        small_stack "$tmp/test" 10000001 1
    fi
done
objdump -dr --no-show-raw-insn "$tmp/probe-finline.o" | sed -n '/^Disassembly/,$p' > probe.asm
readelf -wf "$tmp/probe-finline.o" | sed '${/^$/d;}' > probe.frames
"$check" "$tmp"/*.o
for way in 0 1 2 3 4; do
    if compile -DWAY="$way" -c ms.c -o "$tmp/ms.o" 2>"$tmp/error"; then exit 1; fi
    test ! -e "$tmp/ms.o"
    echo "Win64 case $way refused"
    grep 'ms_abi.*not supported' "$tmp/error" | head -1
done
