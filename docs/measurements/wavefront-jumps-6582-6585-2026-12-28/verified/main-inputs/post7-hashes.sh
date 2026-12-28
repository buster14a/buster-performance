#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; cd "$J"; export LC_ALL=C
printf 'group\ttile\taccepted\trefused\tobjects_sha256\tlogs_sha256\n'
for group in flash focused diagnostics malformed clipped transitions boundaries repeated; do
  for tile in default 16 31 64 257;do
    log="$group-post7-candidate-$tile.log"
    accepted=$(grep -Ec '^(run|accept) (cc|opt) ' "$log" || :)
    refused=$(grep -Ec '^error (cc|opt) ' "$log" || :)
    (
      cd "diag/post7-candidate-$group-$tile"
      for stage in post7-parent post7-candidate;do
        logfiles=( *-"$stage".log )
        objects=( *-"$stage".o )
        test "${#logfiles[@]}" -eq "$((accepted+refused))"
        if ((accepted));then
          test "${#objects[@]}" -eq "$accepted"
          sha256sum "${objects[@]}" | sed -E "s/-$stage\\.o$/.o/" > "$stage.objhashes"
        else
          test ! -f "${objects[0]}"
          : >"$stage.objhashes"
        fi
        sha256sum "${logfiles[@]}" |sed -E "s/-$stage\\.log$/.log/" >"$stage.loghashes"
      done
      cmp post7-{parent,candidate}.objhashes;cmp post7-{parent,candidate}.loghashes
      printf '%s\t%s\t%d\t%d\t%s\t%s\n' "$group" "$tile" "$accepted" "$refused" "$(sha256sum post7-parent.objhashes|cut -c1-64)" "$(sha256sum post7-parent.loghashes|cut -c1-64)"
    )
  done
done
