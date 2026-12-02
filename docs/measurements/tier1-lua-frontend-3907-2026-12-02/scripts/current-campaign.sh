#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ./settings.sh
mkdir -p logs
base=main
candidate=entryedge
compiler=$PWD/current/build/compiler
test -x "$compiler"
mkdir -p current-compilers
cp "$compiler" "current-compilers/$base"
"$lock" timeout -k 5 210 ./current-assemble.sh "$base" "current-compilers/$base" > logs/current-assemble-base.log 2>&1
(cd current && git apply ../entry-edge.patch)
(cd current && BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 "$lock" timeout -k 5 520 ./build.sh --config Release) > logs/current-build-entryedge.log 2>&1
cp "$compiler" "current-compilers/$candidate"
"$lock" timeout -k 5 210 ./current-assemble.sh "$candidate" "current-compilers/$candidate" > logs/current-assemble-entryedge.log 2>&1
for variant in "$base" "$candidate"; do
    status=0
    (cd current && "$lock" timeout -k 5 120 "../current-compilers/$variant" test-ir-optimize) > "logs/test-ir-optimize-$variant.log" 2>&1 || status=$?
    printf '%s\n' "$status" > "logs/test-ir-optimize-$variant.status"
done
./current-rounds.sh
