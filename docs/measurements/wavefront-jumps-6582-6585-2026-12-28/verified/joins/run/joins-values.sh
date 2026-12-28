#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; pair=$1; shift; cd "$J/$pair-candidate-src/src/samples/compiler/values"
out="$J/$pair-values"; mkdir -p "$out"; for unit in init_again vla_scope "$@"; do
  clang -w -O0 -std=gnu17 -c "${unit}_main.c" -o "$out/main.o"
  clang -w -O0 -std=gnu17 -c "$unit.c" -o "$out/ref.o"
  clang "$out/main.o" "$out/ref.o" -lm -o "$out/ref"
  timeout 14 "$out/ref" > "$out/$unit.ref"
  for d in cc opt; do
    args=()
    if [[ $d == opt ]]; then args=(-O2 --opt-verify --opt-report); fi
    for v in "$pair-parent" "$pair-candidate"; do
      base="$out/$unit-$d-$v"
      "$J/$v/buster-$d" -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include -std=gnu17 -w "${args[@]}" -c "$unit.c" -o "$base.o" > "$base.log" 2>&1 || { tail -7 "$base.log"; exit 1; }
      clang "$out/main.o" "$base.o" -lm -o "$out/test"
      timeout 14 "$out/test" > "$base.out"
      cmp "$out/$unit.ref" "$base.out" || { diff -u "$out/$unit.ref" "$base.out"|head -10; exit 1; }
    done
    for ext in o log; do cmp "$out/$unit-$d-$pair-parent.$ext" "$out/$unit-$d-$pair-candidate.$ext"; done
    printf '%s\t%s\t%s\t%s\t%s\n' "$unit" "$d" "$(sha256sum "$base.o" |cut -f1 -d' ')" "$(sha256sum "$base.out" |cut -f1 -d' ')" "$(wc -l < "$base.log")"
  done
done
