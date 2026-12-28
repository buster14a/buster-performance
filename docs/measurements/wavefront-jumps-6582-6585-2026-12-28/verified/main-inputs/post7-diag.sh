#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; cd "$J"; export LC_ALL=C; stage=post7-candidate
for group in flash focused diagnostics malformed clipped transitions boundaries repeated; do
  for tile in default 16 31 64 257; do
    log="$group-$stage-$tile.log"
    bash "$stage-diff.sh" "$stage" "$group" "$tile" > "$log"
    if grep 'FAIL/' "$log"; then exit 1;fi
    cmp "$group-$stage-default.log" "$log"
    cmp "$group-shared-$tile.log" "$log"
    test "$(grep -Ec '^(error|accept|run) (cc|opt) ' "$log")" -eq "$(($(ls "$group"/*.c|wc -l)*2))"
  done
  echo "PASS: $group"
done
awk '/^(error|accept|run) (cc|opt) /{v[$1]++} END{for(i in v)print i,v[i]}' {flash,focused,diagnostics,malformed,clipped,transitions,boundaries,repeated}-"$stage"-{default,16,31,64,257}.log
echo "$stage comparisons PASS"
