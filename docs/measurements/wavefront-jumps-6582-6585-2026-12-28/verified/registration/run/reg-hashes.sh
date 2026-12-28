#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; cd "$J"; export LC_ALL=C
printf 'name\tfiles\tfile_hashes_sha256\n'
for g in reg9-parent reg9-candidate reg10-parent reg10-candidate;do
  h=$(cd "$g-src"; xargs -0 sha256sum < "$J/$g.names" |sha256sum|cut -d' ' -f1)
  n=$(tr -cd '\0' < "$g.names"|wc -c)
  printf '%s\t%s\t%s\n' "$g" "$n" "$h"
done
