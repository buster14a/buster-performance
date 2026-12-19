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

# Exact 1,336 basename-unique musl units (matching wf_gates.c wf_collect_musl_files)
mapfile -t MUSL_FILES < <(
    python3 - "$CORPUS/libc/musl/src" <<'PY'
import os, sys
root = sys.argv[1]
seen = set()
out = []
for sub in sorted(os.listdir(root)):
    sd = os.path.join(root, sub)
    if not os.path.isdir(sd):
        continue
    # Walk depth matching wf_gates (direct .c files and x86_64/ subdir)
    cands = []
    for entry in sorted(os.listdir(sd)):
        p = os.path.join(sd, entry)
        if os.path.isfile(p) and entry.endswith('.c'):
            cands.append((entry, p))
        elif entry == 'x86_64' and os.path.isdir(p):
            for e2 in sorted(os.listdir(p)):
                p2 = os.path.join(p, e2)
                if os.path.isfile(p2) and e2.endswith('.c'):
                    cands.append((e2, p2))
    # wf_gates prefers x86_64 over generic or takes sorted order? Check exact list from our census TSV!
    for base, path in cands:
        if base not in seen:
            seen.add(base)
            out.append(path)
for p in out:
    print(p)
PY
)
# Prefer exact list saved by earlier Wavefront script if present
if [ -f "$DIR/out/musl_files.txt" ]; then
    mapfile -t MUSL_FILES < "$DIR/out/musl_files.txt"
fi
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
        echo ">>> clang $opt -march=x86-64 musl1336"
        "$BIN/wf_bench" --cpu 2 --reps 2 --bytes "$MUSL_BYTES" -- \
            "$CI_CLANG" "$opt" -march=x86-64 "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}"
    done
} | tee "$OUT/compile_clang/part3_musl_x64.txt"

rm -rf /dev/shm/wf_m02_musl
echo "=== POST-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
