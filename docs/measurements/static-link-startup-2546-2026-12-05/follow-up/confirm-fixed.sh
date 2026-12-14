#!/bin/bash
# Repeat the untouched fixed list, stage clocks and warm direct benchmark for the final pair.
set -euo pipefail
cd "$(dirname "$0")"
tag=${1:?candidate label}
candidate=${2:?binary}
for pair in "confirm-base-$tag:base" "confirm-head-$tag:$candidate"; do
    checkout=${pair%%:*}
    bin=${pair#*:}
    mkdir -p "$checkout/build" "/tmp/buster-2546-6b13fa4b/$checkout/cache"
    ln -sfn "$PWD/$bin" "$checkout/build/compiler"
    for flag in '-static' ''; do
        params=()
        if [[ -n $flag ]]; then params+=("$flag"); fi
        XDG_CACHE_HOME="/tmp/buster-2546-6b13fa4b/$checkout/cache" taskset -c 2 "$checkout/build/compiler" "${params[@]}" hello.c -o "/tmp/buster-2546-6b13fa4b/$checkout/prime"
        [[ $("/tmp/buster-2546-6b13fa4b/$checkout/prime") == hello ]]
    done
done
for run in 1 2 3; do
    order=(base head)
    if [[ $run == 2 ]]; then order=(head base); fi
    for side in "${order[@]}"; do
        checkout=confirm-$side-$tag
        for mode in fixed clocks warm; do
            bash replay-primary.sh "$checkout" "$mode" "$run"
        done
    done
done
