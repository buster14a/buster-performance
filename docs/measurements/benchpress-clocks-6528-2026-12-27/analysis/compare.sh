#!/usr/bin/env bash
# One directory per exact manifest. Preserve reader status 3 as well as 0 and 1.
set -euo pipefail
export LC_ALL=C
for dst in "$@"; do
    id=$(basename "$dst")
    test "$(sha256sum "$dst/manifest" | cut -c1-16)" = "$id"
    for tag in base buster-6528; do
        status=0
        ./read-"$tag" "$dst" "$dst/$tag.tsv" >"$dst/$tag.out" || status=$?
        [[ $status == 0 || $status == 1 || $status == 3 ]]
        echo "$status" >"$dst/$tag.status"
    done
    for ext in tsv out status; do
        cmp "$dst/base.$ext" "$dst/buster-6528.$ext"
    done
    tail -1 "$dst/base.tsv"
done
