#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use the original receipt parser and independent, expanded schedule. Only
# the first arm in the projection changes. Extract the pinned tests verbatim.
set -euo pipefail
m=$(realpath "$(dirname "$0")"/../..)
q=$m/relink-qualification-7187-2027-01-01
a=$m/startup-position-7187-2027-01-01
sed -e '/^static bool increased/,$d' \
    -e 's/^static unsigned long long inodes.*/static unsigned long long inodes[48 + 16 * 30];/' \
    -e 's/int a = 0; a < BUSTER_ARMS/int a = first_arm; a < BUSTER_ARMS/' \
    -e 's/int i = 0; i < BUSTER_ARMS/int i = first_arm; i < BUSTER_ARMS/' \
    -e 's/int j = 0; j < i/int j = first_arm; j < i/' \
    -e '/int a = order\[rotations/a\    if (a < first_arm) return;\n    slots[a][sample] = pos;\n    ids[sample] = copy;' \
    "$q/decide.c" >receipts.h
sed -n '/^static int total(/,/^}/p; /^static bool flagged(/,/^}/p' "$a/offline.c" >>receipts.h
