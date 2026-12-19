#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5521-m0-agy"
BIN="$DIR/bin"
OUT="$DIR/out"
CI_CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
mkdir -p "$OUT/compile_clang" /dev/shm/wf_m02_musl

echo "=== PRE-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8

mapfile -t MUSL_FILES < <(python3 -c '
import os
root = "/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/src"
seen, out = set(), []
for sd in sorted(os.listdir(root)):
    d = os.path.join(root, sd)
    if not os.path.isdir(d): continue
    for fn in sorted(os.listdir(d)):
        if fn.endswith(".c") and fn not in seen:
            seen.add(fn); out.append(os.path.join(d, fn))
print("\n".join(out))
')
echo "MUSL_COUNT=${#MUSL_FILES[@]}"
MUSL_BYTES=$(stat -c %s "${MUSL_FILES[@]}" | awk '{s+=$1} END{print s}')
echo "MUSL_BYTES=$MUSL_BYTES"

MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    "-I$CORPUS/libc/musl/arch/x86_64" \
    "-I$CORPUS/libc/musl/arch/generic" \
    "-I$CORPUS/musl-generated/obj/src/internal" \
    "-I$CORPUS/libc/musl/src/include" \
    "-I$CORPUS/libc/musl/src/internal" \
    "-I$CORPUS/musl-generated/obj/include" \
    "-I$CORPUS/libc/musl/include" -c)

{
    cd /dev/shm/wf_m02_musl
    for opt in -O0 -O2 -O3; do
        echo ">>> clang $opt -march=znver5 musl1336"
        "$BIN/wf_bench" --cpu 2 --reps 2 --bytes "$MUSL_BYTES" -- \
            "$CI_CLANG" "$opt" -march=znver5 "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}"
    done
} | tee "$OUT/compile_clang/part3_musl_znver5.txt"

rm -rf /dev/shm/wf_m02_musl
echo "=== POST-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
