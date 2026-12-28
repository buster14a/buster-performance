#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; cd "$J"; dir=$(head -1 que11-status.log); test -d "$dir"; cd "$dir";export LC_ALL=C
printf 'driver\torder\tobjects_or_diagnostics\treports\tdependencies\n' >"$J/que11-extra.tsv"
for d in cc opt;do
for mode in forward reverse tiny; do
  for f in objects reports deps; do cmp "$d-$mode-"{parent,candidate}/$f; done
  printf '%s\t%s' "$d" "$mode" >> "$J/que11-extra.tsv"
  for f in objects reports deps; do printf '\t%s' "$(sha256sum "$d-$mode-parent/$f"|cut -c1-64)" >> "$J/que11-extra.tsv"; done
  printf '\n' >> "$J/que11-extra.tsv"
done
cmp "$d-bad-"{parent,candidate}/refusals
for ((i=0;i<64;i++)); do
    printf '../src/bad%d.c:4: error: a jump into the scope of a variably modified declaration\n' "$i" | cmp - "$d-bad-candidate/bad$i.c.log"
done
printf '%s\trefused\t%s\t-\t-\n' "$d" "$(sha256sum "$d-bad-parent/refusals"|cut -c1-64)" >> "$J/que11-extra.tsv"
done
wc -l "$J/que11-extra.tsv"
head -1 cc-bad-parent/bad0.c.log;head -1 opt-bad-parent/bad0.c.log; wc -l opt-forward-parent/reports
