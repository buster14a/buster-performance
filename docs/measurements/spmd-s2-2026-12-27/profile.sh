#!/bin/bash
set -euo pipefail
out=$(realpath "$1")
repo=$(realpath "$2")
rev=$3
python3 profile.py >"$out/profile.c"
for mode in whole split; do
    mkdir -p "$out/$mode"
    git -C "$repo" archive "$rev" | tar -xf - -C "$out/$mode"
    python3 instrument.py "$out/$mode" "$mode"
    (
        cd "$out/$mode"
        mapfile -d '' -t flags < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
        opts() { awk -v mode="$1" '$1=="buster-opt" && $2==mode {print substr($0,index($0,$3))}' src/buster/app/drivers.flags; }
        clang "${flags[@]}" $(opts compile) -Isrc src/buster/app/opt.c -o "$out/probe-$mode" $(opts link)
    )
    "$out/probe-$mode" -march=znver5 -O2 --opt-strict -c "$out/profile.c" -o "$out/$mode.o" >"$out/$mode.tsv"
done
cmp "$out/whole.o" "$out/split.o"
python3 profile.py "$out/whole.tsv" "$out/split.tsv"
