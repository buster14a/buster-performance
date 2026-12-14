#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
[[ ${BUSTER_9700X_HELD:-} == 1 ]]
repository=${1:?}
id=${2:?}
size=${3:?}
output=${4:?}
[[ "$repository" == buster14a/buster && "$id" =~ ^[0-9]+$ && "$size" =~ ^[0-9]{1,10}$ ]]
work=$(mktemp -d "${output}.chunks.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
export BUSTER_ARTIFACT_ENDPOINT="repos/$repository/actions/artifacts/$id/zip"
export BUSTER_ARTIFACT_PARTS="$work"
chunk=$((24 * 1024 * 1024))
for ((start = 0, index = 0; start < size; start += chunk, index++)); do
    end=$((start + chunk - 1))
    if (( end >= size )); then end=$((size - 1)); fi
    printf '%s %s %04d\n' "$start" "$end" "$index"
done | xargs -P 16 -n 3 bash -euo pipefail -c '
    start=$1
    end=$2
    path="$BUSTER_ARTIFACT_PARTS/$3.part"
    if ! gh api -H "Range: bytes=$start-$end" "$BUSTER_ARTIFACT_ENDPOINT" > "$path" 2> "$path.error"; then
        printf "artifact range %s-%s failed\n" "$start" "$end" >&2
        exit 1
    fi
    size=$(stat -c %s "$path")
    if [[ "$size" -ne "$((end - start + 1))" ]]; then
        printf "artifact range %s-%s returned %s bytes\n" "$start" "$end" "$size" >&2
        exit 1
    fi
' fetch-range
cat -- "$work"/*.part > "$output"
test "$(stat -c %s "$output")" -eq "$size"
