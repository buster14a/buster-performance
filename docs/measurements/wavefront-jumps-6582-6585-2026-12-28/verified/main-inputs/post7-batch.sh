#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail
export LC_ALL=C
new=$1
for mode in default reverse tiny; do
  mapfile -t inputs < <(find "$J/batch" -name 'f*.c' | sort)
  extra=()
  if test "$mode" = reverse; then mapfile -t inputs < <(printf '%s\n' "${inputs[@]}" | sort -r); fi
  if test "$mode" = tiny; then extra=(--tile-target 16); fi
  for drv in cc opt; do
    flags=(-w -std=gnu17 -c "${extra[@]}")
    if [[ $drv == opt ]]; then flags+=(--wf-opt -O2); fi
    for stage in post7-parent "$new"; do
      out="$J/batch-runs/$stage-$mode-$drv"
      mkdir -p "$out"; cd "$out"
      "$J/$stage/buster-$drv" "${flags[@]}" "${inputs[@]}"
      test "$(find . -name '*.o' |wc -l)" = 260
      sha256sum f*.o >objects.sha256
      if [[ "$stage" == "$new" ]]; then
        cmp "$J/batch-runs/post7-parent-$mode-$drv/objects.sha256" objects.sha256
        cmp "$J/batch-runs/$new-default-$drv/objects.sha256" objects.sha256
        gcc -O0 "$J/batch/main.c" f*.o -o suite
        timeout 10 ./suite
        echo "PASS $mode $drv $(sha256sum objects.sha256|cut -c1-64)"
      fi
    done
  done
done
