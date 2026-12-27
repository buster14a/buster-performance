#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -eu
mkdir -p validation
for suite in diag sema calls values preamble driver; do
    for arm in od cf of cd; do
        rc=0
        bash check.sh "$suite" "$arm" >"validation/$suite-$arm.log" 2>&1 || rc=$?
        printf '%s\t%s\t%s\n' "$suite" "$arm" "$rc"
        sleep 1
    done
done
