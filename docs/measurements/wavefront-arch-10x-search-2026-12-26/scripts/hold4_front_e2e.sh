#!/usr/bin/env bash
# Hold 4 (<85s): Non-Strawman Frontend (proto_front_v2) + End-to-End Streaming (proto_e2e_stream)
# Built at 3 Code Placement Pads (0, 528, 1056) on Ryzen 7 9700X (CPU 2) + Zen 5 HW PMCs!
set -euo pipefail

WORK="$HOME/buster-fast-bench/arch10x-agy"
PROTOS="$WORK/protos"
OUT="$WORK/results/hold4"
IN="$WORK/wavefront-inputs"
CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang 2>/dev/null | head -n 1)"
if [ ! -x "$CLANG" ]; then CLANG="$(command -v clang)"; fi
mkdir -p "$OUT" /dev/shm/arch10x-cat

{
sync; sleep 1
    echo "=== BEFORE RECEIPT ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo pid,user,pcpu,comm --sort=-pcpu | head -n 10
} > "$OUT/receipt_before.txt"

# Build concatenated real C corpora (45 MB total, matching exact pinned trees!)
cat $(find "$IN/lua/src" -maxdepth 1 -name '*.c' ! -name 'luac.c' | sort) > /dev/shm/arch10x-cat/lua33.c
cat $(find "$IN/corpus/libc/musl/src" -name '*.c' | sort) > /dev/shm/arch10x-cat/musl.c
cat $(find "$IN/raddebugger/src" -name '*.c' | sort) > /dev/shm/arch10x-cat/rad.c

ZN5="-O3 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"
for p in 0 528 1056; do
    "$CLANG" $ZN5 -DPROTO_PAD_BYTES=$p "$PROTOS/proto_front_v2.c"   -o "$OUT/pf_p${p}" &
    "$CLANG" $ZN5 -DPROTO_PAD_BYTES=$p "$PROTOS/proto_e2e_stream.c" -o "$OUT/pe_p${p}" &
done
wait
sha256sum "$OUT"/pf_p* "$OUT"/pe_p* > "$OUT/sha256.txt"
nm --size-sort -S "$OUT/pf_p0" | grep -E "lex_|run_|t1s_" > "$OUT/pf_sizes.txt" || true
nm --size-sort -S "$OUT/pe_p0" | grep -E "run_|compile_|lower_|flush_" > "$OUT/pe_sizes.txt" || true

# 1. Frontend Shootout (6 arms: v3_split32k, v3_bit31, v3_tile4k, v3_inline, v3_ring, v3_scan) x 3 pads
: > "$OUT/front_3pads.txt"
for p in 0 528 1056; do
    echo "=== FRONT PAD $p ===" >> "$OUT/front_3pads.txt"
    for f in "$IN/corpus/sqlite/sqlite3.c" "$IN/corpus/sqlite/shell.c" /dev/shm/arch10x-cat/lua33.c /dev/shm/arch10x-cat/musl.c /dev/shm/arch10x-cat/rad.c adv_comments adv_longid adv_strings adv_dirs; do
        taskset -c 2 "$OUT/pf_p${p}" "$f" all 5 >> "$OUT/front_3pads.txt"
    done
done

# 2. End-to-End Streaming Shootout (3 non-strawman V3 arms: e0, e1, e2) x 3 pads
: > "$OUT/e2e_3pads.txt"
for p in 0 528 1056; do
    echo "=== E2E PAD $p ===" >> "$OUT/e2e_3pads.txt"
    for f in "$IN/corpus/sqlite/sqlite3.c" "$IN/corpus/sqlite/shell.c" /dev/shm/arch10x-cat/lua33.c /dev/shm/arch10x-cat/musl.c /dev/shm/arch10x-cat/rad.c; do
        taskset -c 2 "$OUT/pe_p${p}" "$f" all 5 >> "$OUT/e2e_3pads.txt"
    done
done

# 3. Zen 5 HW PMCs per arm on sqlite3.c and rad.c (pad 0, 10 reps so startup is tiny)
: > "$OUT/front_pmcs.txt"
for f in "$IN/corpus/sqlite/sqlite3.c" /dev/shm/arch10x-cat/rad.c adv_longid; do
    for arm in v3_split v3_bit31 v3_tile v3_inline v3_ring v3_scan; do
        echo "=== FRONT_PMC inp=$(basename "$f") arm=$arm ===" >> "$OUT/front_pmcs.txt"
        perf stat -x, -e cycles:u,instructions:u,branches:u,branch-misses:u -- taskset -c 2 "$OUT/pf_p0" "$f" "$arm" 8 2>> "$OUT/front_pmcs.txt" >/dev/null
    done
done

: > "$OUT/e2e_pmcs.txt"
for f in "$IN/corpus/sqlite/sqlite3.c" /dev/shm/arch10x-cat/rad.c; do
    for arm in e0 e1 e2; do
        echo "=== E2E_PMC inp=$(basename "$f") arm=$arm ===" >> "$OUT/e2e_pmcs.txt"
        perf stat -x, -e cycles:u,instructions:u,branches:u,branch-misses:u -- taskset -c 2 "$OUT/pe_p0" "$f" "$arm" 8 2>> "$OUT/e2e_pmcs.txt" >/dev/null
    done
done

{
    echo "=== AFTER RECEIPT ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo pid,user,pcpu,comm --sort=-pcpu | head -n 10
} > "$OUT/receipt_after.txt"
rm -rf /dev/shm/arch10x-cat
echo "HOLD4_DONE"
