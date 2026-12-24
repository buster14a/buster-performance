#!/usr/bin/env bash
set -euo pipefail

W="$HOME/buster-fast-bench/5698-agy"
BIN="$W/bin"
RAW="$W/raw"
S="/dev/shm/census-5698-agy"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"

rm -rf "$S"
mkdir -p "$S/musl_stock" "$S/musl_unit" "$S/musl_stages" "$S/musl_nopre" "$S/musl_rep" "$S/sqlite" "$S/copies" "$RAW/stat" "$RAW/unit" "$RAW/stages"

cleanup() {
    rm -rf "$S"
}
trap cleanup EXIT

{
    echo "=== PRE-RUN LOAD & PS ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 15
    echo "=== CPU 2 & SIBLING ==="
    cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || true
    cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || true
} > "$RAW/host_state.txt"

mapfile -t MUSL_FILES < "$W/musl1336.list"
MUSL_FLAGS=(
    -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    "-I$CORPUS/libc/musl/arch/x86_64"
    "-I$CORPUS/libc/musl/arch/generic"
    "-I$CORPUS/musl-generated/obj/src/internal"
    "-I$CORPUS/libc/musl/src/include"
    "-I$CORPUS/libc/musl/src/internal"
    "-I$CORPUS/musl-generated/obj/include"
    "-I$CORPUS/libc/musl/include"
    -c
)
SQLITE_FLAGS=(
    -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
    "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c"
    -o "$S/sqlite/sqlite3.o"
)

# Make 2 fresh non-reflink copies of stock buster-wf-cc in /dev/shm (#5789 physical-frame check)
cp --reflink=never "$BIN/buster-wf-cc" "$S/copies/stock_c1"
cp --reflink=never "$BIN/buster-wf-cc" "$S/copies/stock_c2"
chmod +x "$S/copies/stock_c1" "$S/copies/stock_c2"

# Event groups (<= 4 HW PMCs per pass -> 100.00% running share)
G1="cycles:u,instructions:u,L1-icache-load-misses:u,branch-misses:u"
G2="instructions:u,ic_tag_hit_miss.instruction_cache_miss:u,ic_cache_fill_l2:u,ic_cache_fill_sys:u"
G3="cycles:u,op_cache_hit_miss.op_cache_miss:u,r1000001a0:u,l2_cache_req_stat.ic_access_in_l2:u"
G4="cycles:k,minor-faults,l2_cache_req_stat.ic_fill_miss:u,L1-dcache-load-misses:u"

echo "=== SECTION A: Stock buster-wf-cc perf stat (3 file placements x 4 event groups x 5 reps) ==="
# Untimed warmup
(cd "$S/sqlite" && taskset -c 2 "$BIN/buster-wf-cc" "${SQLITE_FLAGS[@]}")
(cd "$S/musl_stock" && taskset -c 2 "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}")
(cd "$S/musl_stock" && taskset -c 2 "$BIN/buster-wf-cc" --preamble-stats "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" 2> "$RAW/preamble_stats.txt")

for pair in "orig:$BIN/buster-wf-cc" "c1:$S/copies/stock_c1" "c2:$S/copies/stock_c2"; do
    tag="${pair%%:*}"
    exe="${pair#*:}"
    for gname in G1 G2 G3 G4; do
        ev="${!gname}"
        (cd "$S/sqlite" && taskset -c 2 perf stat -j -r 5 -e "$ev" -- "$exe" "${SQLITE_FLAGS[@]}" 2> "$RAW/stat/sqlite_${tag}_${gname}.json")
        (cd "$S/musl_stock" && taskset -c 2 perf stat -j -r 5 -e "$ev" -- "$exe" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" 2> "$RAW/stat/musl_${tag}_${gname}.json")
    done
done

# Also stock perf stat on buster-wf-cc-unit (no --census flags) and buster-wf-cc-stages (no --census flags) for direct comparison
for bpair in "unit_plain:$BIN/buster-wf-cc-unit" "stages_plain:$BIN/buster-wf-cc-stages"; do
    tag="${bpair%%:*}"
    exe="${bpair#*:}"
    for gname in G1 G2 G3; do
        ev="${!gname}"
        (cd "$S/musl_stock" && taskset -c 2 perf stat -j -r 3 -e "$ev" -- "$exe" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" 2> "$RAW/stat/musl_${tag}_${gname}.json")
    done
done

echo "=== SECTION B: Exact .o SHA-256 parity across all 1,336 musl units ==="
(cd "$S/musl_stock" && rm -f ./*.o && taskset -c 2 "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}")
(cd "$S/musl_unit" && rm -f ./*.o && taskset -c 2 "$BIN/buster-wf-cc-unit" --census-pass 1 --census-out "$RAW/unit/musl_p1_r1.tsv" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}")
(cd "$S/musl_stages" && rm -f ./*.o && taskset -c 2 "$BIN/buster-wf-cc-stages" --census-pass 1 --census-out "$RAW/stages/musl_p1_r1.tsv" --census-stage-out "$RAW/stages/musl_stg_p1_r1.tsv" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}")

(cd "$S/musl_stock" && ls -1 *.o | sort | xargs sha256sum) > "$S/sha_stock.txt"
(cd "$S/musl_unit" && ls -1 *.o | sort | xargs sha256sum) > "$S/sha_unit.txt"
(cd "$S/musl_stages" && ls -1 *.o | sort | xargs sha256sum) > "$S/sha_stages.txt"
diff -u "$S/sha_stock.txt" "$S/sha_unit.txt" > "$RAW/parity_unit.diff"
diff -u "$S/sha_stock.txt" "$S/sha_stages.txt" > "$RAW/parity_stages.diff"
{
    echo "stock_count=$(wc -l < "$S/sha_stock.txt")"
    echo "unit_diff_lines=$(wc -l < "$RAW/parity_unit.diff")"
    echo "stages_diff_lines=$(wc -l < "$RAW/parity_stages.diff")"
    sha256sum "$S/sha_stock.txt" "$S/sha_unit.txt" "$S/sha_stages.txt"
} > "$RAW/parity_summary.txt"
cat "$RAW/parity_summary.txt"

echo "=== SECTION C: Per-unit census (buster-wf-cc-unit, TRACE=0, 3 cold reps x 3 passes) ==="
for p in 1 2 3; do
    for r in 1 2 3; do
        if [[ "$p" == "1" && "$r" == "1" ]]; then
            continue # already captured in Section B
        fi
        (cd "$S/musl_unit" && taskset -c 2 "$BIN/buster-wf-cc-unit" --census-pass "$p" --census-out "$RAW/unit/musl_p${p}_r${r}.tsv" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}")
    done
    # --no-preamble-pool control (1 rep x 3 passes)
    (cd "$S/musl_nopre" && taskset -c 2 "$BIN/buster-wf-cc-unit" --no-preamble-pool --census-pass "$p" --census-out "$RAW/unit/musl_nopre_p${p}.tsv" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}")
    # sqlite3.c single-TU reference on the exact same binary (3 reps x 3 passes)
    for r in 1 2 3; do
        (cd "$S/sqlite" && taskset -c 2 "$BIN/buster-wf-cc-unit" --census-pass "$p" --census-out "$RAW/unit/sqlite_p${p}_r${r}.tsv" "${SQLITE_FLAGS[@]}")
    done
done

# Identical-unit repeat-20x control (tiny / medium / large musl units repeated 20x in one batch)
TINY_U="$CORPUS/libc/musl/src/stdlib/abs.c"
MED_U="$CORPUS/libc/musl/src/stdio/fgets.c"
LARGE_U="$CORPUS/libc/musl/src/stdio/vfprintf.c"
for upair in "tiny:$TINY_U" "med:$MED_U" "large:$LARGE_U"; do
    utag="${upair%%:*}"
    upath="${upair#*:}"
    if [[ -f "$upath" ]]; then
        rep_args=()
        for _ in $(seq 1 20); do rep_args+=("$upath"); done
        for p in 1 2 3; do
            (cd "$S/musl_rep" && taskset -c 2 "$BIN/buster-wf-cc-unit" --census-pass "$p" --census-out "$RAW/unit/rep20_${utag}_p${p}.tsv" "${MUSL_FLAGS[@]}" "${rep_args[@]}")
        done
    fi
done

echo "=== SECTION D: Per-unit + per-stage census (buster-wf-cc-stages, TRACE=1, 3 cold reps x 3 passes) ==="
for p in 1 2 3; do
    for r in 1 2 3; do
        if [[ "$p" == "1" && "$r" == "1" ]]; then
            continue # already captured in Section B
        fi
        (cd "$S/musl_stages" && taskset -c 2 "$BIN/buster-wf-cc-stages" --census-pass "$p" --census-out "$RAW/stages/musl_p${p}_r${r}.tsv" --census-stage-out "$RAW/stages/musl_stg_p${p}_r${r}.tsv" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}")
    done
    (cd "$S/sqlite" && taskset -c 2 "$BIN/buster-wf-cc-stages" --census-pass "$p" --census-out "$RAW/stages/sqlite_p${p}.tsv" --census-stage-out "$RAW/stages/sqlite_stg_p${p}.tsv" "${SQLITE_FLAGS[@]}")
done

{
    echo "=== POST-RUN LOAD & PS ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 15
} >> "$RAW/host_state.txt"

echo "CENSUS_5698_OK"
