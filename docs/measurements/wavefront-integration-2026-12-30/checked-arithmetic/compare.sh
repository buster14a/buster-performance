#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin.
set -eu
mkdir -p build
python3 differential.py
clang -O2 -c build/harness.c -o build/harness.o
for app in clang cc opt; do
    case "$app" in
        clang) prog=(clang -O0) ;;
        cc) prog=("${CC_UNDER_TEST:-buster-cc}") ;;
        opt) prog=("${OPT_UNDER_TEST:-buster-opt}" -O2) ;;
    esac
    "${prog[@]}" -c build/diff.c -o "build/$app-diff.o"
    clang -no-pie build/harness.o "build/$app-diff.o" -o "build/$app-diff"
    "build/$app-diff" > "build/$app-diff.bin"
    cmp build/clang-diff.bin "build/$app-diff.bin"
    echo "$app PASS"
done
sha256sum build/*-diff.bin
