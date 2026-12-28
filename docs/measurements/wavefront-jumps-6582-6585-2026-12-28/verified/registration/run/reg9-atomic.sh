#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; cd "$J/reg9-candidate-src/src/samples/compiler/values"
out="$J/reg9-atomic"; mkdir -p "$out"; export LC_ALL=C
for unit in atomic_members atomic_objects atomic_exact; do
  harness="${unit}_main.c"
  if [[ $unit = atomic_exact ]]; then harness="extra/$harness";fi
  clang -w -O0 -std=gnu17 -c "$harness" -o "$out/main.o"
  if [[ $unit = atomic_exact ]]; then
    sed -n '/"text 143/,/80000 10000/p' ../../../tests/compiler/gates_opt.c | sed -e 's/^[[:space:]]*"//' -e 's/".*$//'|tr -d '\n'|sed 's/\\n/\n/g' >"$out/$unit.ref"
    test "$(wc -l < "$out/$unit.ref")" = 7
  else
    clang -w -O0 -std=gnu17 -c "$unit.c" -o "$out/ref.o"
    clang "$out/main.o" "$out/ref.o" -lm -latomic -pthread -o "$out/ref"
    timeout 30 "$out/ref" > "$out/$unit.ref"
  fi
  for d in cc opt; do
    args=()
    if [[ $d == opt ]]; then args=(-O2 --opt-verify --opt-report); fi
    for v in reg9-parent reg9-candidate; do
      base="$out/$unit-$d-$v"
      "$J/$v/buster-$d" -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include -std=gnu17 -w "${args[@]}" -c "$unit.c" -o "$base.o" > "$base.log" 2>&1 || { tail -7 "$base.log" >&2; exit 1; }
      clang "$out/main.o" "$base.o" -lm -latomic -pthread -o "$out/test"
      timeout 30 "$out/test" > "$base.out"
      cmp "$out/$unit.ref" "$base.out" || { diff -u "$out/$unit.ref" "$base.out"|head -10 >&2; exit 1; }
    done
    for ext in o log; do cmp "$out/$unit-$d-reg9-parent.$ext" "$out/$unit-$d-reg9-candidate.$ext"; done
    printf '%s\t%s\t%s\t%s\t%s\n' "$unit" "$d" "$(sha256sum "$base.o" |cut -f1 -d' ')" "$(sha256sum "$base.out" |cut -f1 -d' ')" "$(wc -l < "$base.log")"
  done
done
