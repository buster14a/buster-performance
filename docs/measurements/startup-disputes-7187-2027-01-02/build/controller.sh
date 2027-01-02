#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
r=$(realpath "$(dirname "$0")"/..)
q=$(realpath "$r"/../relink-qualification-7187-2027-01-01)
patch -s --fuzz=0 -o pair.c "$q/capture.c" <"$r/pair.patch"
gcc -O2 -Wall -Wextra -Werror -std=c17 -I"$q" pair.c -o tools/pair
cp "$r"/{PLAN.md,untraced.sh} .
sha256sum PLAN.md tools/pair untraced.sh pair.c focus.tsv lists.sha256 sources.sha256 probes.sha256 four.sha256 build/{layout,private}.sha256 >freeze.sha256
