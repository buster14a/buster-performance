#!/usr/bin/env bash
set -euo pipefail
: "${BASE:?Path to the exact base compiler}"
: "${HEAD_COMPILER:?Path to the exact candidate compiler}"
: "${CORPUS:?Path to the frozen preprocessor-391e729af658 corpus}"
: "${CLANG:?Path to the pinned Clang 23.1.4 executable}"
root=$(cd "$(dirname "$0")" && pwd)
out=${OUTPUT_DIR:-"$PWD/objects"}
mkdir -p "$out/inputs"
out=$(cd "$out" && pwd)
cd "$out"
curl -fsSL https://raw.githubusercontent.com/coreutils/gnulib/eedf47b2d43288f528db62ccd1cd2ce55eda92d4/lib/count-one-bits.h -o inputs/count-one-bits.h
cp "${STDBIT_HEADER:-/usr/include/stdbit.h}" inputs/stdbit.h
sha256sum -c "$root/external-headers.sha256"
flags=(--lanes 1 --predefines "$CORPUS/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$CORPUS/headers/usr/lib/clang/23/include" -isystem "$CORPUS/headers/usr/local/include" -isystem "$CORPUS/headers/usr/include" --tape -c)
"$CLANG" -O2 -march=x86-64 -mno-popcnt -c "$root/oracle.c" -o oracle.o
for side in base head; do
    cc=$BASE
    if [[ $side == head ]]; then cc=$HEAD_COMPILER; fi
    for profile in generic flag zen disabled spoof v2 lastoff laston; do
        case $profile in
            generic) target=(-march=x86-64);;
            flag) target=(-march=x86-64 -mpopcnt);;
            zen) target=(-march=znver5);;
            disabled) target=(-march=znver5 -mno-popcnt);;
            spoof) target=(-march=x86-64 -D__POPCNT__=1);;
            v2) target=(-march=x86-64-v2);;
            lastoff) target=(-march=x86-64 -mpopcnt -mno-popcnt);;
            laston) target=(-march=x86-64 -mno-popcnt -mpopcnt -U__POPCNT__);;
        esac
        obj=masks-$side-$profile.o
        "$cc" "${flags[@]}" "${target[@]}" "$root/masks.c" -o "$obj"
        readelf -p .comment "$obj" | grep -q 'buster tape'
        "$CLANG" -no-pie oracle.o "$obj" -o "oracle-$side-$profile"
        "./oracle-$side-$profile" > "$side-$profile.oracle"
    done
    "$cc" "${flags[@]}" -I"$out/inputs" -D_GL_CONFIG_H_INCLUDED=1 -D_GL_INLINE_HEADER_BEGIN= -D_GL_INLINE_HEADER_END= '-D_GL_INLINE=static inline' -D_GL_ATTRIBUTE_CONST= -isystem "$("$CLANG" -print-resource-dir)/include" "$root/gnulib-client.c" -o "gnu-$side.o"
    "$cc" "${flags[@]}" -I"$out/inputs" "$root/stdbit-client.c" -o "frozen-stdbit-$side.o"
    "$cc" "${flags[@]}" "$root/control.c" -o "control-$side.o"
    "$cc" "${flags[@]}" -I"$CORPUS/sqlite" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "$CORPUS/sqlite/sqlite3.c" -o "sqlite-$side.o"
    for w in 0 1 2; do
        case $w in 0) kernel=gnu;; 1) kernel=frozen-stdbit;; 2) kernel=control;; esac
        readelf -p .comment "$kernel-$side.o" | grep -q 'buster tape'
        "$CLANG" -O2 -DWORK=$w -c "$root/drive.c" -o driver-$w.o
        "$CLANG" -no-pie driver-$w.o "$kernel-$side.o" -o "work-$w-$side"
        "./work-$w-$side" > "work-$w-$side.output"
    done
done
for profile in generic disabled spoof lastoff; do cmp "masks-base-$profile.o" "masks-head-$profile.o"; done
for profile in generic flag zen disabled spoof v2 lastoff laston; do cmp "base-$profile.oracle" "head-$profile.oracle"; done
for w in 0 1 2; do cmp "work-$w-base.output" "work-$w-head.output"; done
cmp control-base.o control-head.o
cmp sqlite-base.o sqlite-head.o
python3 "$root/inspect.py" "$out"
cmp functions.tsv "$root/functions.tsv"
