#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; export LC_ALL=C
printf 'name\trevision_or_tree\ttree\n'
for g in reg9-parent reg9-candidate reg10-parent reg10-candidate;do
  case $g in
    reg9-parent) rev=9662e1a3854b6c28327e29301f1289c4462b1479;;
    reg9-candidate) rev=76ae526bebc842a0f7531b978e7d92e7230bdad8;;
    reg10-parent) rev=73bf657fabbad95140e7947370963ee8d99c6429;;
    reg10-candidate) rev=3a042a44df05bf92e313da4d3e335a0abaa527a6;;
  esac
  git ls-tree -rz --name-only "$rev" |cmp "$J/$g.names" -
  git ls-tree -r "$rev" |awk '{print $3}' > "$J/$g.blobs"
  (cd "$J/$g-src"; tr '\0' '\n' < "$J/$g.names" |git hash-object --stdin-paths) |cmp "$J/$g.blobs" -
  printf '%s\t%s\t%s\n' "$g" "$rev" "$(git rev-parse "$rev^{tree}")"
done
