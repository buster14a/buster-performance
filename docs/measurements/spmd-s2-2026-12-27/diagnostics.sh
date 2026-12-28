#!/bin/bash
set -euo pipefail
out=$(realpath -m "$1")
mkdir -p "$out"
cd "$2"
suite=src/samples/compiler/opt/spmd
for unit in bad helper; do
    count=69
    check=()
    if test "$unit" = helper; then
        count=44
        check=("$suite/helper_check.c")
    fi
    for level in O0 O1 O2 O3 Os Oz Og; do
        for mode in default no-inline; do
            flags=()
            if test "$mode" = no-inline; then flags=(-fno-inline); fi
            "$BUSTER" "-$level" -march=znver5 "${flags[@]}" -DBUSTER_CASE=0 -c "$suite/$unit.c" -o "$out/pass.o"
            clang -O1 -no-pie -fsanitize=undefined -fno-sanitize-recover=all "$out/pass.o" "${check[@]}" -lm -o "$out/pass"
            "$out/pass"
            : >"$out/all"
            for ((n=1; n<=count; ++n)); do
                status=0
                "$BUSTER" "-$level" -march=znver5 "${flags[@]}" "-DBUSTER_CASE=$n" -c "$suite/$unit.c" \
                    -o "$out/fail.o" >"$out/one" 2>&1 || status=$?
                if test "$status" != 1 || ! grep -q '_Foreach' "$out/one"; then
                    echo "failed $unit $level $mode $n" >&2
                    cat "$out/one" >&2
                    exit 1
                fi
                if test "$level.$mode" = O0.default; then
                    cp "$out/one" "$out/$unit.$n"
                else
                    cmp "$out/$unit.$n" "$out/one"
                fi
                cat "$out/one" >>"$out/all"
            done
            echo "$unit $level $mode $count $(sha256sum "$out/all" | cut -d' ' -f1)"
        done
    done
done
