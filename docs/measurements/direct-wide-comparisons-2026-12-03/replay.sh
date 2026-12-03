#!/usr/bin/env bash
set -euo pipefail
src=$(cd "$(dirname "$0")" && pwd)
: "${BASE:?set BASE}" "${HEAD_COMPILER:?set HEAD_COMPILER}" "${CLANG:?set CLANG}" "${RIPE_SNAPSHOT:?set RIPE_SNAPSHOT}"
mkdir -p "${OUTPUT_DIR:?set OUTPUT_DIR}"
cd "$OUTPUT_DIR"
echo "8a49ddb265bbc2788ba245a38fed4f263b5aa6755f38d0e8c680bb32b68d076e  $RIPE_SNAPSHOT" | sha256sum -c -
"$CLANG" -O2 "$src/prep.c" -o prep
bzip2 -dc "$RIPE_SNAPSHOT" | ./prep ranges.bin
echo "b03cd9b167dfd9a65623d21ec5c2edc93a54a700d3e841b72bf354a21db48eb2  ranges.bin" | sha256sum -c -
for driver in range wide abi block; do "$CLANG" -O2 -c "$src/$driver-driver.c" -o "$driver-driver.o"; done
for side in base head; do
    bin=$BASE; [[ $side != head ]] || bin=$HEAD_COMPILER
    for mode in direct full opt; do
        flags=(); case $mode in full) flags=(--no-direct);; opt) flags=(--tier1);; esac
        for unit in range active; do
            "$bin" --lanes 1 "${flags[@]}" -std=gnu17 -c "$src/$unit.c" -o "$unit-$side-$mode.o"
            if [[ $mode == direct ]]; then readelf -p .comment "$unit-$side-$mode.o" | grep -Fq 'buster direct'; fi
        done
        "$CLANG" -no-pie range-driver.o "range-$side-$mode.o" "active-$side-$mode.o" -o lookup
        ./lookup ranges.bin active | tee "active-$side-$mode.log"
        status=0; ./lookup ranges.bin lookup > "lookup-$side-$mode.log" || status=$?
        cat "lookup-$side-$mode.log"
        if [[ $side == base && $mode == direct ]]; then
            test "$status" = 1
            grep -Eq 'mismatches=[1-9][0-9]*$' "lookup-$side-$mode.log"
        else
            test "$status" = 0
            grep -Eq 'checksum=1768696033 mismatches=0$' "lookup-$side-$mode.log"
        fi
    done
    "$bin" --lanes 1 -std=gnu17 -c "$src/wide.c" -o "wide-$side.o"
    "$CLANG" -no-pie wide-driver.o "wide-$side.o" -o oracle
    status=0; ./oracle > "oracle-$side.log" || status=$?
    cat "oracle-$side.log"
    if [[ $side == base ]]; then test "$status" = 1; else test "$status" = 0; fi
done
for unit in range active wide abi-callers abi-callees block-call block-recv; do
    "$CLANG" -O2 -c "$src/$unit.c" -o "$unit-clang.o"
done
"$CLANG" -no-pie range-driver.o range-clang.o active-clang.o -o lookup
./lookup ranges.bin lookup
./lookup ranges.bin active
"$CLANG" -no-pie wide-driver.o wide-clang.o -o oracle
./oracle
for unit in abi-callers abi-callees block-call block-recv; do
    "$HEAD_COMPILER" --lanes 1 -std=gnu17 -c "$src/$unit.c" -o "$unit-head.o"
    readelf -p .comment "$unit-head.o" | grep -Fq 'buster direct'
done
for caller in clang head; do
    for callee in clang head; do
        "$CLANG" -no-pie abi-driver.o "abi-callers-$caller.o" "abi-callees-$callee.o" -o abi
        ./abi
        "$CLANG" -no-pie block-driver.o "block-call-$caller.o" "block-recv-$callee.o" -o block
        ./block
    done
done
