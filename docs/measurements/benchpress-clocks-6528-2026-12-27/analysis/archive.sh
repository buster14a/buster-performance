#!/usr/bin/env bash
# From the record directory with a full buster-performance clone as argument 1.
set -euo pipefail
export LC_ALL=C
repo=$1
tip=ab65c7e64beeed013951f758359be8ddb45eb9e9
mkdir "$2"
while IFS=$'\t' read -r id dir log rev format; do
    dst=$2/$id
    mkdir "$dst"
    git -C "$repo" show "$tip:$dir/manifest" >"$dst/manifest"
    test "$(sha256sum "$dst/manifest" | cut -c1-16)" = "$id"
    git -C "$repo" show "$tip:$log" | ./archive_log >"$dst/log.tsv"
    if [[ $format == xz ]]; then
        git -C "$repo" show "$rev:$dir/raw.tar.xz" | tar -xJf - -C "$dst"
    else
        git -C "$repo" archive --prefix=raw/ "$rev:$dir/raw" | tar -xf - -C "$dst"
    fi
    echo "AMD Ryzen 7 9700X 8-Core Processor" >"$dst/machine"
    echo "$id"
done <sources.tsv
