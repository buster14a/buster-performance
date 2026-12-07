#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#2042's check of the relinked Lua programs (scripts/relink.sh) on benchpress, inside ONE exclusive.sh
# acquisition: every side's program of every link order runs once on the measurement CPU with the trials' own command
# and output check, against the frozen expected digest.
set -euo pipefail
export LC_ALL=C TZ=UTC
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
out="$root/host-preparation-relink"
mkdir "$out"
cp /var/lib/buster-9700x/owner "$out/lock-owner.txt" 2>/dev/null || true
# shellcheck source=/dev/null
source <(grep -v -E '^(experiment_sha256|frozen_host|collector_source)=' "$root/frozen/suite.sh")
check=$(mktemp -d /dev/shm/canary-2042-relink.XXXXXXXX)
trap 'rm -rf -- "$check"' EXIT
failures=0
for side in base candidate slowdown; do
    for o in "${orders[@]}"; do
        check_output lua-arithmetic "$side" "$o" "$check/product" >> "$out/products.tsv" || failures=$((failures + 1))
    done
done
printf 'failures\t%s\n' "$failures" > "$out/summary.tsv"
test "$failures" -eq 0
