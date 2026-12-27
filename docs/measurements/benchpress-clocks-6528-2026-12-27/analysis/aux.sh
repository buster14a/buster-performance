#!/usr/bin/env bash
# Exact offline production readers for optional workload context. No remote lookup.
set -euo pipefail
export LC_ALL=C
k=$1
shift
for dst in "$@"; do
    id=$(basename "$dst")
    test "$(sha256sum "$dst/manifest" | cut -c1-16)" = "$id"
    for tag in base buster-6528; do
        status=0
        ./aux-"$tag" "$k" "$dst" >"$dst/$tag.out" 2>"$dst/$tag.tsv" || status=$?
        [[ $status == 0 || $status == 1 || $status == 3 ]]
        printf "%s\t%s\t%d\n" "$k" "$id" "$status" | cmp - "$dst/$tag.tsv"
    done
    cmp "$dst/base.out" "$dst/buster-6528.out"
    cat "$dst/base.tsv"
done
