#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; export LC_ALL=C; cd "$J"; pair=$1; mkdir -p "$pair-structure"; cd "$pair-structure"
clang -std=c17 -O2 -Wall -Wextra -Werror ../structgen.c -o gen
for n in 16 32 64 128 256 512; do for mode in 0 1 2 3; do
  f="$n-$mode"; ./gen "$n" "$mode" > "$f.c"
  for d in cc opt; do
    flags=()
    if test "$d" = opt;then flags=(-O2 --wf-opt --opt-verify --opt-report); fi
    for v in "$pair-parent" "$pair-candidate"; do
      base="$v-$d-$f"
      timeout 18 "../$v/buster-$d" -w "${flags[@]}" -std=gnu17 -c "$f.c" -o "$base.o" > "$base.log" 2>&1 || { tail -7 "$base.log" >&2; exit 1; }
      clang "$base.o" -o test; (ulimit -s 256; timeout 12 ./test)
    done
    for ext in o log; do cmp "$pair-parent-$d-$f.$ext" "$pair-candidate-$d-$f.$ext"; done
    printf '%s\t%s\t%s\t%s\t%s\n' "$n" "$mode" "$d" "$(sha256sum "$base.o"|cut -c1-64)" "$(wc -l < "$base.log")"
  done
done; done
