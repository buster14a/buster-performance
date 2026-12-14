#!/usr/bin/env bash
# buster#2042 pilot, outside the frozen experiment: A/A noise of single Lua units of different sizes, with the
# revised recipe (BUSTER_EXIT_HELPER=0, two copies, 15 rounds), and their --lanes 1 objects against the bundle's.
set -uo pipefail
root=$HOME/buster-fast-bench/2042-claude
out=$1
mkdir -p "$out"
source <(grep -v -E '^(experiment_sha256|frozen_host|collector_source)=' "$root/frozen/suite.sh")
collector="$root/trees/base/build/placements/compiler-0"
cp /var/lib/buster-9700x/owner "$out/lock-owner.txt"
vm() { grep -E '^(compact_stall|thp_fault_fallback|pgmigrate_success) ' /proc/vmstat | tr '\n' ' '; echo; }
for unit in lparser ltable lstring; do
    shm=$(mktemp -d /dev/shm/canary-2042-noise.XXXXXXXX)
    (cd "$root/inputs/lua-5.4.8/src" && env "${measure_env[@]}" taskset -c 2 "$collector" --lanes 1 "${lua_flags[@]}" -c -o "$shm/check.o" "$unit.c")
    printf '%s\t%s\t%s\n' "$unit" "$(sha256sum < "$shm/check.o" | cut -d' ' -f1)" "$(sha256sum < "$root/bundle/base/objects/$unit.o" | cut -d' ' -f1)" >> "$out/objects.tsv"
    builds=()
    for role in main head main-again; do for p in "${placements[@]}"; do builds+=(--build "$role" "$(executable lua-unit-object base "$p")"); done; done
    sync
    echo "before $(vm)" > "$out/$unit.vm"
    (cd "$root/inputs/lua-5.4.8/src" && env "${measure_env[@]}" timeout -k 5s 60s taskset -c 2 "$collector" time-runs --runs 15 --warmups 1 --copies 2 --directory "$shm" "${builds[@]}" --list --lanes 1 "${lua_flags[@]}" -c -o "$shm/product.o" "$unit.c") > "$shm/observations.txt" 2>&1
    echo "after $(vm)" >> "$out/$unit.vm"
    cp "$shm/observations.txt" "$out/$unit.txt"
    rm -rf -- "$shm"
done
cat /proc/loadavg > "$out/load-after"
