#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; cd "$J"; pair=$1; export LC_ALL=C; out="$J/$pair-cases"; mkdir -p "$out"; ab="$pair-parent $pair-candidate"
for drv in cc opt; do
  flags=(-std=gnu17 -w)
  if [[ $drv = opt ]]; then flags+=(-O2 --opt-verify --opt-report); fi
  for src in review-multi.c review-edited.c focused/neg_*.c; do
    stem=${src##*/}; stem=${stem%.c}
    for v in $ab; do
      err="$out/$stem-$drv-$v.err"; rc=0
      timeout 10 "$J/$v/buster-$drv" "${flags[@]}" -c "$src" -o "$err.o" >"$err" 2>&1 || rc=$?
      test "$rc" = 1; test ! -f "$err.o"
    done
    cmp "$out/$stem-$drv-$pair-parent.err" "$out/$stem-$drv-$pair-candidate.err"
    printf 'diagnostics\t%s\t%s\t%s\t%s\n' "$drv" "$stem" "$(sha256sum "$out/$stem-$drv-$pair-parent.err"|cut -c1-64)" "$(sha256sum "$out/$stem-$drv-$pair-candidate.err"|cut -c1-64)"
  done
  pad=''
  for ((n=0; n<64; n++)); do
    sed "s/^{$/{$pad/" review-select.c >"$out/aligned.c"
    for v in $ab; do
      base="$out/$v-$drv"
      "$J/$v/buster-$drv" "${flags[@]}" -c "$out/aligned.c" -o "$base.o" > "$base.log" 2>&1 || { tail -5 "$base.log"; exit 1; }
      if [[ $drv = opt ]]; then cmp review4-out/fallbacks.txt "$base.log"; fi
      clang "$base.o" review4-out/caller.o -o "$base"; (ulimit -s 256; timeout 12 "$base") > "$base.out"
      cmp "$base.out" review4-out/clang-0.txt
    done
    cmp "$out/$pair-parent-$drv.o" "$out/$pair-candidate-$drv.o"
    printf 'object+run\t%s\t%s\t%s\t%s\n' "$drv" "$n" "$(sha256sum "$out/$pair-parent-$drv.o"|cut -c1-64)" "$(sha256sum "$out/$pair-candidate-$drv.o"|cut -c1-64)"
    pad="$pad;"
  done
done
