#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
[[ ${BUSTER_9700X_HELD:-} == 1 ]]
root=$(cd -- "$(dirname -- "$0")" && pwd)
cd "$root"
endpoint=repos/buster14a/buster/actions/artifacts/15643178599/zip
: > transport-probe.tsv
measure_range()
{
    local offset=$1 output=$2
    local start=$((offset * 1048576)) end=$(((offset + 2) * 1048576 - 1))
    timeout -k 2 14 gh api -H "Range: bytes=$start-$end" "$endpoint" > "$output" 2> "$output.errors"
    test "$(stat -c %s "$output")" -eq 2097152
    cmp -s -- "$output" <(dd if=bundle.zip bs=1M skip="$offset" count=2 status=none)
}
started=$EPOCHREALTIME
measure_range 2 transport-single.bin
printf 'one\t%s\t%s\t2097152\n' "$started" "$EPOCHREALTIME" >> transport-probe.tsv
started=$EPOCHREALTIME
declare -a children
for offset in 4 6 8 10; do
    measure_range "$offset" "transport-$offset.bin" &
    children+=("$!")
done
for child in "${children[@]}"; do wait "$child"; done
printf 'four\t%s\t%s\t8388608\n' "$started" "$EPOCHREALTIME" >> transport-probe.tsv
