#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; cd "$J"; export LC_ALL=C
controls() {
  local pair=$1; shift
  for group in values control structure; do
    echo "$pair $group"
    bash "joins-$group.sh" "$pair" "$@" > "$pair-$group.tsv" || { tail -6 "$pair-$group.tsv";exit 1; }
    wc -l "$pair-$group.tsv"
  done
}
controls add6656 complex_to_scalar record_layout vector_large vector_places
controls add6694 attr_place one_reader own_align request_align
controls add6696 specifiers
