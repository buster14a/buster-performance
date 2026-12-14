#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ./settings.sh
snapshot_load
sha256sum -c --quiet executables.sha256
for binary in "$PWD"/exe/lua-*; do
    for workload in calls tables strings arithmetic closures; do
        (cd "$INPUTS/lua" && taskset -c "$BENCH_CPU" "$binary" "$workload.lua") > checks/out
        cmp checks/out "$INPUTS/ref/$workload-clang0.out"
    done
    printf '%s ok\n' "${binary##*/}"
done
snapshot_load
rm checks/out
