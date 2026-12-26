#!/bin/bash
set -euo pipefail
out=$PWD
mapfile -d '' -t arch < "$W/flags"
for arm; do
    (cd "$arm" && clang -std=c17 -O3 "${arch[@]}" -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc -Itools/wavefront "$out/livecheck.c" -lm -o "$out/$arm-live")
    for d in lvm sqlite3 raddbg; do
        "./$arm-live" "$d.wfir" > "$arm-$d.live"
        sha256sum "$arm-$d.live"
        if [[ $arm != base ]]; then cmp "base-$d.live" "$arm-$d.live";fi
    done
done
