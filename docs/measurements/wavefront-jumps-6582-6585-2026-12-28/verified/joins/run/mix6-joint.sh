#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; cd "$J"; mkdir -p mix6-joint; out="$J/mix6-joint"; for ref in clang gcc; do
  for level in 0 2; do
    "$ref" -w -std=gnu17 -O"$level" mix6-joint.c -o "$out/$ref-$level"; timeout 5 "$out/$ref-$level" || { echo "$ref failed $level"; exit 1; }
  done
done
for d in cc opt; do
  args=()
  if [[ $d == opt ]]; then args=(-O2 --opt-verify --opt-report); fi
  for v in mix6-parent mix6-candidate; do
    "$v/buster-$d" -std=gnu17 -w "${args[@]}" -c mix6-joint.c -o "$out/$v-$d.o" > "$out/$v-$d.log" 2>&1 || { cat "$out/$v-$d.log"; exit 1; }
    clang "$out/$v-$d.o" -o "$out/$v-$d"; timeout 6 "$out/$v-$d" || { echo "$v-$d runtime failed"; exit 1; }
    cat "$out/$v-$d.log"
    sha256sum "mix6-joint/$v-$d.o"
  done
  cmp "$out/mix6-parent-$d.o" "$out/mix6-candidate-$d.o"
  cmp "$out/mix6-parent-$d.log" "$out/mix6-candidate-$d.log"
done
