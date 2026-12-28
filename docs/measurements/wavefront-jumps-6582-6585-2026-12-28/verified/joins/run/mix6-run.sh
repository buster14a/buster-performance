#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; cd "$J"; export LC_ALL=C
bash mix6-joint.sh >mix6-joint.log || { tail -7 mix6-joint.log;exit 1; }
bash mix6-kw.sh
for group in values control structure; do
  bash "joins-$group.sh" mix6 list_names redeclare init_str_reuse ternary_wide sizeof_operand library_builtins pointee_addr >"mix6-$group.tsv" || { echo failed-$group; tail -7 "mix6-$group.tsv"|cut -c1-157;exit 1; }
  wc -l "mix6-$group.tsv";sha256sum "mix6-$group.tsv"
done
test 148 -eq "$(wc -l <mix6-control.tsv)"
test 18 -eq "$(wc -l <mix6-values.tsv)"
test 48 -eq "$(wc -l <mix6-structure.tsv)"
echo "[integration] OK"
