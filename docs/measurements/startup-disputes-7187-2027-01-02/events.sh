#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
export LC_ALL=C
{
    grep '^original' tables/pairs.tsv
    for f in trace/streams/cyc?/p*_r*_t6?_?.script.xz; do
        [[ "$f" =~ /cyc([0-6])/p(0|1056)_r([0-9][0-9])_(t6[ps])_([01])\.script\.xz$ ]]
        test "$((10#${BASH_REMATCH[3]} / 4))" = "${BASH_REMATCH[1]}"
        echo STREAM "$f" "${BASH_REMATCH[@]:2}"
        sed 's/^/WAIT /' "${f%.script.xz}.out"
        echo EVENTS
        xzcat "$f"
        echo ENDSTREAM
    done
} | awk -f events.awk
