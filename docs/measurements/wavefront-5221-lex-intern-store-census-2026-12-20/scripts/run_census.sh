#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Runs stock-native and probe-native across all 7 pinned corpora + 2 synthetic dense C17 fixtures,
# verifies 1,376/1,376 byte-for-byte .o SHA-256 parity, and saves raw P5221 census output.
set -euo pipefail
export LC_ALL=C

ROOT="${1:?usage: run_census.sh BUILD_ROOT}"
STOCK="$ROOT/stock-native"
PROBE="$ROOT/probe-native"
CORP="${BUSTER_CORPUS:-/home/david/dev/buster-corpus}"
LUA_DIR="${BUSTER_LUA_DIR:-/home/david/buster-lab/inputs/lua-5.4.8/src}"
RAD_BUILD="${BUSTER_RAD_BUILD:-$ROOT/inputs/raddebugger/build}"

OUT_STOCK="$ROOT/out_stock"
OUT_PROBE="$ROOT/out_probe"
RAW_OUT="$ROOT/raw_counts.txt"
PARITY_LOG="$ROOT/parity_1376_log.txt"

rm -rf "$OUT_STOCK" "$OUT_PROBE" "$RAW_OUT" "$PARITY_LOG"
mkdir -p "$OUT_STOCK/lua33" "$OUT_STOCK/musl1336" "$OUT_PROBE/lua33" "$OUT_PROBE/musl1336"

mapfile -t FT_FLAGS < <(pkg-config --cflags freetype2 | tr ' ' '\n' | sed '/^$/d')
CLANG_RES="$(clang -print-resource-dir)"
RAD_BASE=(
    -c -w -O0 -g -mcx16
    -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
    '-DBUILD_GIT_HASH="5b0d5f6"'
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc -I../src -I../local
    "${FT_FLAGS[@]}"
    -isystem "$CLANG_RES/include" -isystem /usr/include
)

LUA_SRCS=()
for f in "$LUA_DIR"/*.c; do
    if [[ ${f##*/} != luac.c ]]; then
        LUA_SRCS+=("$f")
    fi
done

declare -A musl_seen=()
MUSL_SRCS=()
M="$CORP/libc/musl"
for f in "$M/src/"*/x86_64/*.c "$M/src/"*/*.c; do
    base=${f##*/}
    if [[ ! -v "musl_seen[$base]" ]]; then
        MUSL_SRCS+=("$f")
        musl_seen[$base]=1
    fi
done

run_one_pair() {
    local name="$1"
    echo "=== $name ===" >> "$RAW_OUT"
    case "$name" in
        sqlite3|shell)
            "$STOCK" -c -w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION \
                "$CORP/sqlite/$name.c" -o "$OUT_STOCK/$name.o"
            "$PROBE" -c -w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION \
                "$CORP/sqlite/$name.c" -o "$OUT_PROBE/$name.o" 2>> "$RAW_OUT"
            ;;
        lua33)
            (cd "$OUT_STOCK/lua33" && "$STOCK" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_SRCS[@]}")
            (cd "$OUT_PROBE/lua33" && "$PROBE" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_SRCS[@]}" 2>> "$RAW_OUT")
            ;;
        musl1336)
            local mflags=(
                -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
                "-I$M/arch/x86_64" "-I$M/arch/generic" "-I$CORP/musl-generated/obj/src/internal"
                "-I$M/src/include" "-I$M/src/internal" "-I$CORP/musl-generated/obj/include" "-I$M/include"
                -c
            )
            (cd "$OUT_STOCK/musl1336" && "$STOCK" "${mflags[@]}" "${MUSL_SRCS[@]}")
            (cd "$OUT_PROBE/musl1336" && "$PROBE" "${mflags[@]}" "${MUSL_SRCS[@]}" 2>> "$RAW_OUT")
            ;;
        radbin|lnk|raddbg)
            local unit=""
            case "$name" in
                radbin) unit="../src/radbin/radbin_main.c" ;;
                lnk)    unit="../src/linker/lnk.c" ;;
                raddbg) unit="../src/raddbg/raddbg_main.c" ;;
            esac
            if [[ $name == lnk ]]; then
                # Start early in a fresh wall-clock second so __TIME__ matches between stock and probe.
                local ok=0
                for attempt in 1 2 3 4 5; do
                    while (( 10#$(date +%N) > 150000000 )); do :; done
                    local t0 t1
                    t0=$(date +%s)
                    (cd "$RAD_BUILD" && "$STOCK" "${RAD_BASE[@]}" "$unit" -o "$OUT_STOCK/$name.o")
                    (cd "$RAD_BUILD" && "$PROBE" "${RAD_BASE[@]}" "$unit" -o "$OUT_PROBE/$name.o" 2> "$ROOT/lnk_probe.tmp")
                    t1=$(date +%s)
                    if [[ $t0 == "$t1" ]] && cmp -s "$OUT_STOCK/$name.o" "$OUT_PROBE/$name.o"; then
                        cat "$ROOT/lnk_probe.tmp" >> "$RAW_OUT"
                        rm -f "$ROOT/lnk_probe.tmp"
                        ok=1
                        break
                    fi
                done
                if [[ $ok -ne 1 ]]; then
                    echo "FAIL: lnk parity did not match within 5 same-second attempts" >&2
                    exit 1
                fi
            else
                (cd "$RAD_BUILD" && "$STOCK" "${RAD_BASE[@]}" "$unit" -o "$OUT_STOCK/$name.o")
                (cd "$RAD_BUILD" && "$PROBE" "${RAD_BASE[@]}" "$unit" -o "$OUT_PROBE/$name.o" 2>> "$RAW_OUT")
            fi
            ;;
        dense_punct|mixed_density)
            "$STOCK" -c -w "$ROOT/inputs/$name.c" -o "$OUT_STOCK/$name.o"
            "$PROBE" -c -w "$ROOT/inputs/$name.c" -o "$OUT_PROBE/$name.o" 2>> "$RAW_OUT"
            ;;
        *)
            echo "unknown workload: $name" >&2
            exit 2
            ;;
    esac
}

for w in sqlite3 shell lua33 musl1336 radbin lnk raddbg dense_punct mixed_density; do
    run_one_pair "$w"
done

(cd "$OUT_STOCK" && find . -type f -name '*.o' | sort | xargs sha256sum) > "$ROOT/stock_objects.sha256"
(cd "$OUT_PROBE" && find . -type f -name '*.o' | sort | xargs sha256sum) > "$ROOT/probe_objects.sha256"

total=$(wc -l < "$ROOT/stock_objects.sha256")
if diff -u "$ROOT/stock_objects.sha256" "$ROOT/probe_objects.sha256" > "$ROOT/parity_diff.txt"; then
    {
        echo "PARITY_PASS: $total/$total byte-identical .o objects (stock vs probe)"
        echo "  single+unity: sqlite3, shell, radbin, lnk (same-second __TIME__), raddbg (5)"
        echo "  batches: lua33 ($(ls "$OUT_STOCK/lua33"/*.o | wc -l)), musl1336 ($(ls "$OUT_STOCK/musl1336"/*.o | wc -l))"
        echo "  synthetic: dense_punct, mixed_density (2)"
    } | tee "$PARITY_LOG"
else
    echo "PARITY_FAIL: see $ROOT/parity_diff.txt" >&2
    head -n 30 "$ROOT/parity_diff.txt" >&2
    exit 1
fi
