#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#2042's one preparation on benchpress, run inside ONE exclusive.sh acquisition after the off-host bundles and
# source trees are unpacked under ROOT (trees/SIDE with build/placements/compiler-N.unbaked, bundle/SIDE, inputs/).
# It bakes each placement's tables (the step #2035 defers to a qualified CPU), checks every baked compiler's products
# and the Lua programs against the off-host expected digests, regenerates Lua's objects with each side's baked
# compiler to show that they are the bundle's byte for byte, and records the baked identities.
set -euo pipefail
export LC_ALL=C TZ=UTC
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
out="$root/host-preparation"
mkdir "$out"
started=$(date +%s%N)
cp /var/lib/buster-9700x/owner "$out/lock-owner.txt" 2>/dev/null || true
cat /proc/loadavg > "$out/load-before"
hash() { sha256sum | cut -d' ' -f1; }
placements=(0 16 32 48 2048 2064 2080 2096)
units=(lua lvm lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm
       lundump lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit)
for side in base candidate slowdown; do
    for p in "${placements[@]}"; do
        compiler="$root/trees/$side/build/placements/compiler-$p"
        env BUSTER_EXIT_HELPER=0 "$compiler.unbaked" bake-tables "$compiler.baked" > "$out/bake-$side-$p.log" 2>&1
        chmod 0755 "$compiler.baked"
        mv -T -- "$compiler.baked" "$compiler"
        env BUSTER_EXIT_HELPER=0 taskset -c 2 "$compiler" test-baked-tables >> "$out/bake-$side-$p.log" 2>&1
        printf '%s\t%s\t%s\t%s\n' "$side" "$p" "$(hash < "$compiler.unbaked")" "$(hash < "$compiler")" >> "$out/baked.tsv"
    done
done
baked=$(date +%s%N)
# Every product of every executable the trials time, against the off-host expectations, with the trials' own commands
# and output check (frozen/suite.sh's check_output, without the experiment identities that do not exist yet).
# shellcheck source=/dev/null
source <(grep -v -E '^(experiment_sha256|frozen_host|collector_source)=' "$root/frozen/suite.sh")
check=$(mktemp -d /dev/shm/canary-2042-prepare.XXXXXXXX)
trap 'rm -rf -- "$check"' EXIT
failures=0
for side in base candidate slowdown; do
    for p in "${placements[@]}"; do
        check_output sqlite-object "$side" "$p" "$check/product" >> "$out/products.tsv" || failures=$((failures + 1))
        check_output lua-unit-object "$side" "$p" "$check/product" >> "$out/products.tsv" || failures=$((failures + 1))
    done
    for o in "${orders[@]}"; do
        check_output lua-arithmetic "$side" "$o" "$check/product" >> "$out/products.tsv" || failures=$((failures + 1))
    done
    # Lua's objects again, from this side's baked placement 0, compiled as the off-host preparation compiled them:
    # they must be the bundle's byte for byte.
    mkdir "$check/$side"
    for unit in "${units[@]}"; do
        (cd -- "$root/inputs/lua-5.4.8/src" && taskset -c "$measure_cpu" "$root/trees/$side/build/placements/compiler-0" "${lua_flags[@]}" -c -o "$check/$side/$unit.o" "$unit.c")
        if ! cmp -s "$check/$side/$unit.o" "$root/bundle/$side/objects/$unit.o"; then
            printf 'lua object %s differs (%s)\n' "$unit" "$side" >> "$out/failures.txt"
            failures=$((failures + 1))
        fi
    done
done
# SQLite's object, linked with the portfolio's query probe, here where its znver5 code can run.
clang=$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin | head -1)/clang
for side in base candidate; do
    "$clang" -I "$corpus/sqlite" "$root/inputs/sqlite-query.c" "$root/bundle/$side/sqlite3.o" -lm -o "$check/query-$side"
    if taskset -c 2 "$check/query-$side"; then echo "sqlite query passed ($side)" >> "$out/oracles.txt"; else failures=$((failures + 1)); fi
done
cat /proc/loadavg > "$out/load-after"
printf 'started_ns\t%s\nbaked_ns\t%s\nfinished_ns\t%s\nfailures\t%s\n' "$started" "$baked" "$(date +%s%N)" "$failures" > "$out/summary.tsv"
test "$failures" -eq 0
