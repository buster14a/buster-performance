#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")" && pwd)
: "${BASE:?}" "${HEAD_COMPILER:?}" "${CLANG:?}" "${LLVM_DWARFDUMP:?}" "${SQLITE_BUILD:?}" "${BUSTER_FROZEN_CORPUS:?}" "${OUTPUT_DIR:?}" "${DEBUG_INPUTS:?}"
bash "$root/setup-inputs.sh" "$DEBUG_INPUTS" "$SQLITE_BUILD" "$BUSTER_FROZEN_CORPUS"
python3 "$root/extra-inputs.py" "$DEBUG_INPUTS"
(cd "$DEBUG_INPUTS"; sha256sum -c "$root/inputs.sha256")
mkdir -p "$OUTPUT_DIR"; cd "$OUTPUT_DIR"
"$CLANG" -O2 -c "$root/map-driver.c" -o map-driver.o
for n in sqlite-marked sqlite-unmarked lemon map-2 map-256 map-4096 map-16384 plain-map-16384 shadow limit-65534 limit-65535; do
    for side in base head; do
        bin=$BASE; [[ $side != head ]] || bin=$HEAD_COMPILER
        bash "$root/workload.sh" "$bin" "$n" "$PWD/$n-$side.o"
        if [[ $n != limit-65535 ]]; then readelf -p .comment "$n-$side.o" | grep -Fq 'buster tape'; fi
        case "$n" in
          map-*) "$LLVM_DWARFDUMP" --verify "$n-$side.o" > "$n-$side.verify"
            "$LLVM_DWARFDUMP" --debug-line "$n-$side.o" > "$n-$side.lines"
            python3 "$root/check-rows.py" "$n-$side.lines" "$DEBUG_INPUTS/$n.tsv"
            "$CLANG" -no-pie map-driver.o "$n-$side.o" -o "$n-$side"
            "./$n-$side" "${n#map-}" > "$n-$side.output";;
          shadow) "$LLVM_DWARFDUMP" --debug-line "$n-$side.o" > "$n-$side.lines"
            python3 "$root/check-shadow.py" "$n-$side.lines";;
        esac
    done
    cmp "$n-base.o" "$n-head.o"
    if [[ $n = map-* ]]; then cmp "$n-base.output" "$n-head.output"; cat "$n-head.output"; fi
done
