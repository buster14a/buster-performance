#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail

controller=$(realpath -- "${1:?replay.sh BUSTER_CHECKOUT NEW_OUTPUT}")
output=$(realpath -m -- "${2:?replay.sh BUSTER_CHECKOUT NEW_OUTPUT}")
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
mkdir "$output"
cc -std=c17 -D_GNU_SOURCE -O2 -Wall -Wextra -Werror "$controller/tools/performance/paired.c" -lm -o "$output/paired"
base=8ec8ec8e2459ad457cabbdf0ee1796cb27d6c340
candidate=e4cb8961a46ac274f9b52775393eaaa8fcc2889e
for cohort in aa paired; do
    head=$candidate
    if [[ "$cohort" == aa ]]; then head=$base; fi
    for profile in nightly targeted; do
        for cores in 1 2 4 8; do
            name=$cohort-$profile-$cores
            bash "$controller/tools/ci/compiler-portfolio-profile.sh" replay "$profile" "$cores" "$base" "$head" \
                "$root/raw/$name/capture" "$output/paired" > "$output/$name.jsonl"
        done
    done
done
