#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5490-lex-directives/scripts/common.sh"

mkdir -p "$ROOT/bin" "$ROOT/results" "$ROOT/logs" "$SHM_ROOT/verify_text" "$SHM_ROOT/ref_objs"

CC_FLAGS=(-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror
          -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start
          "-I$ROOT/src/src")

# Hold 1: Build stock and -gline-tables-only binaries
run_locked "Census #5490 build stock + gline-tables-only" 120 bash -c '
set -euo pipefail
CLANG="$1"; ROOT="$2"; shift 2
"$CLANG" "$@" "$ROOT/src/tools/wavefront/wf_cc.c" -o "$ROOT/bin/buster-wf-cc-stock"
"$CLANG" "$@" -gline-tables-only "$ROOT/src/tools/wavefront/wf_cc.c" -o "$ROOT/bin/buster-wf-cc-stock-g"
' _ "$CLANG" "$ROOT" "${CC_FLAGS[@]}" 2> "$ROOT/logs/build_stock.err"

# Offline (no lock): verify exact .text (and executable section) byte-identity & collect section sizes
PROV="$ROOT/results/provenance.txt"
{
    echo "date_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "host=$(uname -n)"
    echo "kernel=$(uname -r)"
    echo "cpu_model=$(lscpu | awk -F: "/Model name/{gsub(/^[ \t]+/,\"\",\$2); print \$2; exit}")"
    echo "cpu2_governor=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor)"
    echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo N/A)"
    echo "origin_main_sha=a8718545394531359781c10b19429195f5e12888"
    echo "clang_path=$CLANG"
    echo "clang_version=$("$CLANG" --version | head -n1)"
    echo "perf_version=$(perf --version)"
    echo "perf_event_paranoid=$(cat /proc/sys/kernel/perf_event_paranoid)"
    echo "perf_event_max_sample_rate=$(cat /proc/sys/kernel/perf_event_max_sample_rate)"
    echo "nmi_watchdog=$(cat /proc/sys/kernel/nmi_watchdog)"
} > "$PROV"

echo "=== SECTION BYTE-IDENTITY CHECK ===" >> "$PROV"
readelf -SW "$ROOT/bin/buster-wf-cc-stock" | awk '$2 ~ /^\.text/ {print $2, $6}' > "$SHM_ROOT/verify_text/stock_secs.txt"
readelf -SW "$ROOT/bin/buster-wf-cc-stock-g" | awk '$2 ~ /^\.text/ {print $2, $6}' > "$SHM_ROOT/verify_text/stock_g_secs.txt"
diff -u "$SHM_ROOT/verify_text/stock_secs.txt" "$SHM_ROOT/verify_text/stock_g_secs.txt"

ALL_IDENTICAL=1
while read -r sec hexsz; do
    clean_sec="${sec#.}"
    objcopy --dump-section "${sec}=$SHM_ROOT/verify_text/s_${clean_sec}.bin" "$ROOT/bin/buster-wf-cc-stock" /dev/null
    objcopy --dump-section "${sec}=$SHM_ROOT/verify_text/g_${clean_sec}.bin" "$ROOT/bin/buster-wf-cc-stock-g" /dev/null
    h_s=$(sha256sum "$SHM_ROOT/verify_text/s_${clean_sec}.bin" | awk '{print $1}')
    h_g=$(sha256sum "$SHM_ROOT/verify_text/g_${clean_sec}.bin" | awk '{print $1}')
    sz_dec=$((16#$hexsz))
    match="IDENTICAL"
    if [ "$h_s" != "$h_g" ]; then
        match="DIFFERS"
        ALL_IDENTICAL=0
    fi
    printf "sec=%-24s bytes=%7d stock=%s gline=%s status=%s\n" "$sec" "$sz_dec" "$h_s" "$h_g" "$match" | tee -a "$PROV"
done < "$SHM_ROOT/verify_text/stock_secs.txt"

echo "ALL_TEXT_SECTIONS_IDENTICAL=$ALL_IDENTICAL" | tee -a "$PROV"
if [ "$ALL_IDENTICAL" != "1" ]; then
    echo "FATAL: .text sections differ between stock and -gline-tables-only!" >&2
    exit 1
fi

# Dump symbol table sizes for all directive-related symbols
nm -S --size-sort "$ROOT/bin/buster-wf-cc-stock-g" | grep -E ' wf_(handle_directive|warp_directive|skip_dir_line|pp_tail_is_ws|register_define|pp_define_full|prefetch_define|unregister_define|try_eval_if|pp_eval_if|pp_if_name_value|ifx_|if_parse_|if_skip_|is_macro_defined|try_get_macro_int|pp_handle_include|pp_pop_include|pp_push_|pp_open_or_vfs|vfs_ht_|hdr_guard|pp_detect_guard|cond_hdr_|hdr_try_match|hdr_rec_|pp_handle_pragma|pp_handle_line|cond_pop|cond_close|pp_parse_macro_body|t1_intern_24|t1s_intern_8|intern_l2|define_tag_name|def_note_mac|def_bump_mac|lookup_ident_bloom)' > "$ROOT/results/directive_symbol_sizes.txt" || true

# Hold 2: Generate 1,374 reference .o SHA-256 hashes using stock binary
run_locked "Census #5490 reference 1,374 objects (stock)" 90 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5490-lex-directives/scripts/common.sh"
STOCK="$ROOT/bin/buster-wf-cc-stock"
OUTDIR="$SHM_ROOT/ref_objs"
rm -rf "$OUTDIR" && mkdir -p "$OUTDIR"
for c in sqlite3 shell lua musl radbin lnk raddbg; do
    setup_corpus_vars "$c"
    mkdir -p "$OUTDIR/$c"
    if [ "$CORP_SINGLE" = "1" ]; then
        (cd "$CORP_CWD" && taskset -c 2 "$STOCK" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/$c/${c}.o")
    else
        (cd "$OUTDIR/$c" && taskset -c 2 "$STOCK" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    fi
done
' 2> "$ROOT/logs/ref_objs.err"

(cd "$SHM_ROOT/ref_objs" && find . -type f -name '*.o' | sed 's|^\./||' | LC_ALL=C sort | xargs sha256sum) > "$ROOT/results/ref_objects.sha256"
echo "REF_OBJECTS_COUNT=$(wc -l < "$ROOT/results/ref_objects.sha256")" | tee -a "$PROV"
rm -rf "$SHM_ROOT/verify_text" "$SHM_ROOT/ref_objs"
echo "BUILD_STOCK_DONE"
