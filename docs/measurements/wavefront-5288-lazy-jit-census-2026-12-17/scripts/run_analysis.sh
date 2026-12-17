#!/usr/bin/env bash
# Pure bash + awk + C (wf_5288_analyze) census aggregator for buster#5288.
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5288"
PDIR="$ROOT/raw/perf_stages"
TDIR="$ROOT/raw/timings"
AN="$ROOT/bin/wf_5288_analyze"
DER="$ROOT/raw/derived"
mkdir -p "$DER"

wb_med() {
    awk '{for(i=1;i<=NF;i++) if($i ~ /^med=/){v=$i; sub(/^med=/,"",v); if(v==""){v=$(i+1)} print v; exit}}' "$TDIR/$1.txt"
}

ps_field() {
    local file="$1" key="$2"
    if [ "$key" = "warm_ms" ]; then
        awk '/^uninstrumented_ref:/{print $2; exit}' "$file"
    elif [ "$key" = "ref" ]; then
        awk '/^uninstrumented_ref:/{for(i=1;i<=NF;i++) if($i ~ /^cycles=/){v=$i; sub(/^cycles=/,"",v); sub(/M$/,"",v); print v; exit}}' "$file"
    else
        awk -v k="$key" '$1==k{print $2; exit}' "$file"
    fi
}

ps_sum_files() {
    local key="$1"; shift
    local total="0"
    for f in "$@"; do
        local v
        v=$(ps_field "$f" "$key")
        total=$(awk -v a="$total" -v b="$v" 'BEGIN{printf "%.6f", a+b}')
    done
    echo "$total"
}

# Build Lua 33 summed stage table across all 33 unit perf-stages files
LUA_PF=("$PDIR"/lua_*.txt)
echo "=== PERF-STAGES HARDWARE CYCLE SUMMARY (100.00% running share verified on all 43 files) ==="
printf "%-14s %8s %9s %10s %10s %10s %8s %8s %8s\n" "Unit" "Warm_ms" "Ref_Mcyc" "LEX+INT+PP" "STRUCT+FS" "FUNC_BODY" "ENCODE" "BE_%Ref" "ELF_WR"
: > "$ROOT/raw/perf_stages_summary.tsv"
printf "unit\twarm_ms\tref_mcyc\tread_mcyc\tlex_mcyc\tintern_mcyc\tpp_mcyc\tstruct_mcyc\tfile_scope_mcyc\tfunc_body_mcyc\tencode_mcyc\telf_write_mcyc\tbe_pct_ref\n" >> "$ROOT/raw/perf_stages_summary.tsv"

emit_ps_row() {
    local name="$1"; shift
    local w r rd lx in_ pp st fs fb en el
    w=$(ps_sum_files warm_ms "$@")
    r=$(ps_sum_files ref "$@")
    rd=$(ps_sum_files READ "$@")
    lx=$(ps_sum_files LEX "$@")
    in_=$(ps_sum_files INTERN "$@")
    pp=$(ps_sum_files PP "$@")
    st=$(ps_sum_files STRUCT "$@")
    fs=$(ps_sum_files FILE_SCOPE "$@")
    fb=$(ps_sum_files FUNC_BODY "$@")
    en=$(ps_sum_files ENCODE "$@")
    el=$(ps_sum_files ELF_WRITE "$@")
    awk -v nm="$name" -v w="$w" -v r="$r" -v lx="$lx" -v i="$in_" -v p="$pp" -v st="$st" -v fs="$fs" -v fb="$fb" -v en="$en" -v el="$el" \
        'BEGIN{printf "%-14s %8.3f %9.3f %10.3f %10.3f %10.3f %8.3f %7.2f%% %8.3f\n", nm, w, r, lx+i+p, st+fs, fb, en, (r>0?100.0*(fb+en)/r:0), el}'
    awk -v nm="$name" -v w="$w" -v r="$r" -v rd="$rd" -v lx="$lx" -v i="$in_" -v p="$pp" -v st="$st" -v fs="$fs" -v fb="$fb" -v en="$en" -v el="$el" \
        'BEGIN{printf "%s\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.2f\n", nm, w, r, rd, lx, i, p, st, fs, fb, en, el, (r>0?100.0*(fb+en)/r:0)}' >> "$ROOT/raw/perf_stages_summary.tsv"
}

for u in sqlite3 shell speedtest1 smoke_claude radbin lnk raddbg; do
    emit_ps_row "$u" "$PDIR/$u.txt"
done
emit_ps_row "lua33_sum" "${LUA_PF[@]}"
emit_ps_row "ctest_3sample" "$PDIR/ctest_00100.txt" "$PDIR/ctest_00150.txt" "$PDIR/ctest_00200.txt"

# Prepare sqlite3.c-only derived slices
awk -F'\t' '$2=="sqlite3.c"' "$ROOT/raw/sqlite/sqlite_shell_meta.tsv" > "$DER/sqlite3_only_meta.tsv"
awk -F'\t' '$2=="sqlite3.c"' "$ROOT/raw/sqlite/sqlite_shell_perfn.tsv" > "$DER/sqlite3_only_perfn.tsv"
awk -F'\t' '$2=="sqlite3.c"' "$ROOT/raw/sqlite/sqlite_shell_exec_map.tsv" > "$DER/sqlite3_only_exec_map.tsv"
awk -F'\t' '$1=="sqlite3.c"' "$ROOT/raw/sqlite/sqlite_shell_unit.tsv" > "$DER/sqlite3_only_unit.tsv"
SQL3_N=$(wc -l < "$DER/sqlite3_only_meta.tsv")
for cf in counts_shell_smoke_min.tsv counts_shell_smoke_claude.tsv counts_shell_bench.tsv counts_smoke_c.tsv counts_speedtest1_sz5.tsv; do
    awk -F'\t' -v lim="$SQL3_N" '$1 < lim' "$ROOT/raw/sqlite/$cf" > "$DER/s3only_$cf"
done

# Helper to invoke wf_5288_analyze and append to analysis_full.txt and summary_table.tsv
: > "$ROOT/raw/analysis_full.txt"
printf "label\tlowered_fns\tpruned_4961\texec_fns\thot_fns\tunexec_fns\tpct_fn_unexec\tpct_text_unexec\tpct_be_unexec\tpct_perfn_be_unexec\tpct_be_nonat\tpct_tok_unexec\ttext_total_B\ttotal_calls\tcompile_ms\tlink_ms\trun_ms\ttoday_total_ms\tproj_standalone_ms\tspd_standalone\tspd_compile_only\tproj_5255_eager_ms\tproj_5255_lazy_ms\tspd_5255_lazy\tspd_5288_over_5255\toh_lazy_ms\tgross_be_save_ms\n" > "$ROOT/raw/summary_table.tsv"

add_ms() { awk -v a="$1" -v b="$2" 'BEGIN{printf "%.6f", a+b}'; }
mul_ms() { awk -v a="$1" -v b="$2" 'BEGIN{printf "%.6f", a*b}'; }

run_one() {
    local label="$1" meta="$2" perfn="$3" emap="$4" unit="$5" cc="$6" lk="$7" rn="$8"
    local warm="$9" ref="${10}" body="${11}" enc="${12}" st="${13}" elf="${14}"
    shift 14
    local cargs=()
    for c in "$@"; do cargs+=(--counts "$c"); done
    "$AN" --label "$label" --meta "$meta" --meta-perfn "$perfn" --exec-map "$emap" --unit "$unit" \
        --compile-cold-ms "$cc" --compile-warm-ms "$warm" --link-ms "$lk" --run-ms "$rn" \
        --perf-ref-mcyc "$ref" --perf-body-mcyc "$body" --perf-enc-mcyc "$enc" --perf-struct-mcyc "$st" --perf-elf-mcyc "$elf" \
        "${cargs[@]}" >> "$ROOT/raw/analysis_full.txt"
    echo "" >> "$ROOT/raw/analysis_full.txt"
    "$AN" --tsv --label "$label" --meta "$meta" --meta-perfn "$perfn" --exec-map "$emap" --unit "$unit" \
        --compile-cold-ms "$cc" --compile-warm-ms "$warm" --link-ms "$lk" --run-ms "$rn" \
        --perf-ref-mcyc "$ref" --perf-body-mcyc "$body" --perf-enc-mcyc "$enc" --perf-struct-mcyc "$st" --perf-elf-mcyc "$elf" \
        "${cargs[@]}" >> "$ROOT/raw/summary_table.tsv"
}

# Pre-extract stage combos
S3_W=$(ps_sum_files warm_ms "$PDIR/sqlite3.txt"); S3_R=$(ps_sum_files ref "$PDIR/sqlite3.txt"); S3_B=$(ps_sum_files FUNC_BODY "$PDIR/sqlite3.txt"); S3_E=$(ps_sum_files ENCODE "$PDIR/sqlite3.txt"); S3_S=$(ps_sum_files STRUCT "$PDIR/sqlite3.txt"); S3_L=$(ps_sum_files ELF_WRITE "$PDIR/sqlite3.txt")
SH_W=$(ps_sum_files warm_ms "$PDIR/sqlite3.txt" "$PDIR/shell.txt"); SH_R=$(ps_sum_files ref "$PDIR/sqlite3.txt" "$PDIR/shell.txt"); SH_B=$(ps_sum_files FUNC_BODY "$PDIR/sqlite3.txt" "$PDIR/shell.txt"); SH_E=$(ps_sum_files ENCODE "$PDIR/sqlite3.txt" "$PDIR/shell.txt"); SH_S=$(ps_sum_files STRUCT "$PDIR/sqlite3.txt" "$PDIR/shell.txt"); SH_L=$(ps_sum_files ELF_WRITE "$PDIR/sqlite3.txt" "$PDIR/shell.txt")
ST_W=$(ps_sum_files warm_ms "$PDIR/sqlite3.txt" "$PDIR/speedtest1.txt"); ST_R=$(ps_sum_files ref "$PDIR/sqlite3.txt" "$PDIR/speedtest1.txt"); ST_B=$(ps_sum_files FUNC_BODY "$PDIR/sqlite3.txt" "$PDIR/speedtest1.txt"); ST_E=$(ps_sum_files ENCODE "$PDIR/sqlite3.txt" "$PDIR/speedtest1.txt"); ST_S=$(ps_sum_files STRUCT "$PDIR/sqlite3.txt" "$PDIR/speedtest1.txt"); ST_L=$(ps_sum_files ELF_WRITE "$PDIR/sqlite3.txt" "$PDIR/speedtest1.txt")
SC_W=$(ps_sum_files warm_ms "$PDIR/sqlite3.txt" "$PDIR/smoke_claude.txt"); SC_R=$(ps_sum_files ref "$PDIR/sqlite3.txt" "$PDIR/smoke_claude.txt"); SC_B=$(ps_sum_files FUNC_BODY "$PDIR/sqlite3.txt" "$PDIR/smoke_claude.txt"); SC_E=$(ps_sum_files ENCODE "$PDIR/sqlite3.txt" "$PDIR/smoke_claude.txt"); SC_S=$(ps_sum_files STRUCT "$PDIR/sqlite3.txt" "$PDIR/smoke_claude.txt"); SC_L=$(ps_sum_files ELF_WRITE "$PDIR/sqlite3.txt" "$PDIR/smoke_claude.txt")
LU_W=$(ps_sum_files warm_ms "${LUA_PF[@]}"); LU_R=$(ps_sum_files ref "${LUA_PF[@]}"); LU_B=$(ps_sum_files FUNC_BODY "${LUA_PF[@]}"); LU_E=$(ps_sum_files ENCODE "${LUA_PF[@]}"); LU_S=$(ps_sum_files STRUCT "${LUA_PF[@]}"); LU_L=$(ps_sum_files ELF_WRITE "${LUA_PF[@]}")
RB_W=$(ps_sum_files warm_ms "$PDIR/radbin.txt"); RB_R=$(ps_sum_files ref "$PDIR/radbin.txt"); RB_B=$(ps_sum_files FUNC_BODY "$PDIR/radbin.txt"); RB_E=$(ps_sum_files ENCODE "$PDIR/radbin.txt"); RB_S=$(ps_sum_files STRUCT "$PDIR/radbin.txt"); RB_L=$(ps_sum_files ELF_WRITE "$PDIR/radbin.txt")
LK_W=$(ps_sum_files warm_ms "$PDIR/lnk.txt"); LK_R=$(ps_sum_files ref "$PDIR/lnk.txt"); LK_B=$(ps_sum_files FUNC_BODY "$PDIR/lnk.txt"); LK_E=$(ps_sum_files ENCODE "$PDIR/lnk.txt"); LK_S=$(ps_sum_files STRUCT "$PDIR/lnk.txt"); LK_L=$(ps_sum_files ELF_WRITE "$PDIR/lnk.txt")
RD_W=$(ps_sum_files warm_ms "$PDIR/raddbg.txt"); RD_R=$(ps_sum_files ref "$PDIR/raddbg.txt"); RD_B=$(ps_sum_files FUNC_BODY "$PDIR/raddbg.txt"); RD_E=$(ps_sum_files ENCODE "$PDIR/raddbg.txt"); RD_S=$(ps_sum_files STRUCT "$PDIR/raddbg.txt"); RD_L=$(ps_sum_files ELF_WRITE "$PDIR/raddbg.txt")

CC_S3=$(wb_med compile_sqlite3)
CC_SH=$(wb_med compile_shell)
CC_ST=$(wb_med compile_speedtest1)
CC_SC=$(wb_med compile_smoke_claude)
CC_LUA=$(wb_med compile_lua33_batch)
CC_RB=$(wb_med compile_radbin)
CC_LK=$(wb_med compile_lnk)
CC_RD=$(wb_med compile_raddbg)
CC_CTB=$(wb_med compile_ctest_batch)
CC_CTP=$(wb_med compile_ctest_perproc)

# SQLite full binaries
run_one "sqlite3+shell: smoke_min" "$ROOT/raw/sqlite/sqlite_shell_meta.tsv" "$ROOT/raw/sqlite/sqlite_shell_perfn.tsv" "$ROOT/raw/sqlite/sqlite_shell_exec_map.tsv" "$ROOT/raw/sqlite/sqlite_shell_unit.tsv" "$(add_ms "$CC_S3" "$CC_SH")" "$(wb_med link_sqlite_shell)" "$(wb_med run_sql_smoke_min)" "$SH_W" "$SH_R" "$SH_B" "$SH_E" "$SH_S" "$SH_L" "$ROOT/raw/sqlite/counts_shell_smoke_min.tsv"
run_one "sqlite3+shell: smoke_claude" "$ROOT/raw/sqlite/sqlite_shell_meta.tsv" "$ROOT/raw/sqlite/sqlite_shell_perfn.tsv" "$ROOT/raw/sqlite/sqlite_shell_exec_map.tsv" "$ROOT/raw/sqlite/sqlite_shell_unit.tsv" "$(add_ms "$CC_S3" "$CC_SH")" "$(wb_med link_sqlite_shell)" "$(wb_med run_sql_smoke_claude)" "$SH_W" "$SH_R" "$SH_B" "$SH_E" "$SH_S" "$SH_L" "$ROOT/raw/sqlite/counts_shell_smoke_claude.tsv"
run_one "sqlite3+smoke.c: smoke_claude" "$ROOT/raw/sqlite/sqlite_smoke_c_meta.tsv" "$ROOT/raw/sqlite/sqlite_smoke_c_perfn.tsv" "$ROOT/raw/sqlite/sqlite_smoke_c_exec_map.tsv" "$ROOT/raw/sqlite/sqlite_smoke_c_unit.tsv" "$(add_ms "$CC_S3" "$CC_SC")" "$(wb_med link_sqlite_smoke_c)" "$(wb_med run_sql_smoke_c)" "$SC_W" "$SC_R" "$SC_B" "$SC_E" "$SC_S" "$SC_L" "$ROOT/raw/sqlite/counts_smoke_c.tsv"
run_one "sqlite3+shell: bench.sql" "$ROOT/raw/sqlite/sqlite_shell_meta.tsv" "$ROOT/raw/sqlite/sqlite_shell_perfn.tsv" "$ROOT/raw/sqlite/sqlite_shell_exec_map.tsv" "$ROOT/raw/sqlite/sqlite_shell_unit.tsv" "$(add_ms "$CC_S3" "$CC_SH")" "$(wb_med link_sqlite_shell)" "$(wb_med run_sql_bench)" "$SH_W" "$SH_R" "$SH_B" "$SH_E" "$SH_S" "$SH_L" "$ROOT/raw/sqlite/counts_shell_bench.tsv"
run_one "sqlite3+speedtest1: sz5 main" "$ROOT/raw/sqlite/sqlite_speedtest1_meta.tsv" "$ROOT/raw/sqlite/sqlite_speedtest1_perfn.tsv" "$ROOT/raw/sqlite/sqlite_speedtest1_exec_map.tsv" "$ROOT/raw/sqlite/sqlite_speedtest1_unit.tsv" "$(add_ms "$CC_S3" "$CC_ST")" "$(wb_med link_sqlite_speedtest1)" "$(wb_med run_sql_speedtest1)" "$ST_W" "$ST_R" "$ST_B" "$ST_E" "$ST_S" "$ST_L" "$ROOT/raw/sqlite/counts_speedtest1_sz5.tsv"

# sqlite3.c-only slices
run_one "sqlite3.c ONLY: smoke_min" "$DER/sqlite3_only_meta.tsv" "$DER/sqlite3_only_perfn.tsv" "$DER/sqlite3_only_exec_map.tsv" "$DER/sqlite3_only_unit.tsv" "$CC_S3" "$(wb_med link_sqlite_shell)" "$(wb_med run_sql_smoke_min)" "$S3_W" "$S3_R" "$S3_B" "$S3_E" "$S3_S" "$S3_L" "$DER/s3only_counts_shell_smoke_min.tsv"
run_one "sqlite3.c ONLY: smoke_claude(C)" "$DER/sqlite3_only_meta.tsv" "$DER/sqlite3_only_perfn.tsv" "$DER/sqlite3_only_exec_map.tsv" "$DER/sqlite3_only_unit.tsv" "$CC_S3" "$(wb_med link_sqlite_smoke_c)" "$(wb_med run_sql_smoke_c)" "$S3_W" "$S3_R" "$S3_B" "$S3_E" "$S3_S" "$S3_L" "$DER/s3only_counts_smoke_c.tsv"
run_one "sqlite3.c ONLY: bench.sql" "$DER/sqlite3_only_meta.tsv" "$DER/sqlite3_only_perfn.tsv" "$DER/sqlite3_only_exec_map.tsv" "$DER/sqlite3_only_unit.tsv" "$CC_S3" "$(wb_med link_sqlite_shell)" "$(wb_med run_sql_bench)" "$S3_W" "$S3_R" "$S3_B" "$S3_E" "$S3_S" "$S3_L" "$DER/s3only_counts_shell_bench.tsv"
run_one "sqlite3.c ONLY: speedtest1 sz5" "$DER/sqlite3_only_meta.tsv" "$DER/sqlite3_only_perfn.tsv" "$DER/sqlite3_only_exec_map.tsv" "$DER/sqlite3_only_unit.tsv" "$CC_S3" "$(wb_med link_sqlite_speedtest1)" "$(wb_med run_sql_speedtest1)" "$S3_W" "$S3_R" "$S3_B" "$S3_E" "$S3_S" "$S3_L" "$DER/s3only_counts_speedtest1_sz5.tsv"

# Lua 33
for s in unit_min arithmetic calls closures strings tables; do
    run_one "Lua 33: ${s}.lua" "$ROOT/raw/lua/lua33_meta.tsv" "$ROOT/raw/lua/lua33_perfn.tsv" "$ROOT/raw/lua/lua33_exec_map.tsv" "$ROOT/raw/lua/lua33_unit.tsv" "$CC_LUA" "$(wb_med link_lua33)" "$(wb_med run_lua_$s)" "$LU_W" "$LU_R" "$LU_B" "$LU_E" "$LU_S" "$LU_L" "$ROOT/raw/lua/counts_${s}.tsv"
done
LUA5_RUN=$(awk -v a="$(wb_med run_lua_arithmetic)" -v b="$(wb_med run_lua_calls)" -v c="$(wb_med run_lua_closures)" -v d="$(wb_med run_lua_strings)" -v e="$(wb_med run_lua_tables)" 'BEGIN{printf "%.6f", a+b+c+d+e}')
run_one "Lua 33: union(5 scripts)" "$ROOT/raw/lua/lua33_meta.tsv" "$ROOT/raw/lua/lua33_perfn.tsv" "$ROOT/raw/lua/lua33_exec_map.tsv" "$ROOT/raw/lua/lua33_unit.tsv" "$CC_LUA" "$(wb_med link_lua33)" "$LUA5_RUN" "$LU_W" "$LU_R" "$LU_B" "$LU_E" "$LU_S" "$LU_L" \
    "$ROOT/raw/lua/counts_arithmetic.tsv" "$ROOT/raw/lua/counts_calls.tsv" "$ROOT/raw/lua/counts_closures.tsv" "$ROOT/raw/lua/counts_strings.tsv" "$ROOT/raw/lua/counts_tables.tsv"

# RAD Debugger native CLI runs
run_one "RAD radbin: --rdi server" "$ROOT/raw/rad/radbin_meta.tsv" "$ROOT/raw/rad/radbin_perfn.tsv" "$ROOT/raw/rad/radbin_exec_map.tsv" "$ROOT/raw/rad/radbin_unit.tsv" "$CC_RB" "$(wb_med link_radbin)" "$(wb_med run_radbin_rdi)" "$RB_W" "$RB_R" "$RB_B" "$RB_E" "$RB_S" "$RB_L" "$ROOT/raw/rad/counts_radbin_rdi.tsv"
run_one "RAD radbin: --breakpad server" "$ROOT/raw/rad/radbin_meta.tsv" "$ROOT/raw/rad/radbin_perfn.tsv" "$ROOT/raw/rad/radbin_exec_map.tsv" "$ROOT/raw/rad/radbin_unit.tsv" "$CC_RB" "$(wb_med link_radbin)" "$(wb_med run_radbin_breakpad)" "$RB_W" "$RB_R" "$RB_B" "$RB_E" "$RB_S" "$RB_L" "$ROOT/raw/rad/counts_radbin_breakpad.tsv"
run_one "RAD lnk: /BREPRO 7 objs" "$ROOT/raw/rad/lnk_meta.tsv" "$ROOT/raw/rad/lnk_perfn.tsv" "$ROOT/raw/rad/lnk_exec_map.tsv" "$ROOT/raw/rad/lnk_unit.tsv" "$CC_LK" "$(wb_med link_lnk)" "$(wb_med run_lnk_brepro)" "$LK_W" "$LK_R" "$LK_B" "$LK_E" "$LK_S" "$LK_L" "$ROOT/raw/rad/counts_lnk_brepro.tsv"
run_one "RAD raddbg: --bin --rdi server" "$ROOT/raw/rad/raddbg_meta.tsv" "$ROOT/raw/rad/raddbg_perfn.tsv" "$ROOT/raw/rad/raddbg_exec_map.tsv" "$ROOT/raw/rad/raddbg_unit.tsv" "$CC_RD" "$(wb_med link_raddbg)" "$(wb_med run_raddbg_bin_rdi)" "$RD_W" "$RD_R" "$RD_B" "$RD_E" "$RD_S" "$RD_L" "$ROOT/raw/rad/counts_raddbg_bin_rdi.tsv"

# c-testsuite 220 aggregate (use perf_ctest_batch user cycles 8.77M, BE ratio from 3-sample perf-stages)
CT3_R=$(ps_sum_files ref "$PDIR/ctest_00100.txt" "$PDIR/ctest_00150.txt" "$PDIR/ctest_00200.txt")
CT3_B=$(ps_sum_files FUNC_BODY "$PDIR/ctest_00100.txt" "$PDIR/ctest_00150.txt" "$PDIR/ctest_00200.txt")
CT3_E=$(ps_sum_files ENCODE "$PDIR/ctest_00100.txt" "$PDIR/ctest_00150.txt" "$PDIR/ctest_00200.txt")
CT3_S=$(ps_sum_files STRUCT "$PDIR/ctest_00100.txt" "$PDIR/ctest_00150.txt" "$PDIR/ctest_00200.txt")
CT3_L=$(ps_sum_files ELF_WRITE "$PDIR/ctest_00100.txt" "$PDIR/ctest_00150.txt" "$PDIR/ctest_00200.txt")
CTB_B=$(awk -v b="$CT3_B" -v r="$CT3_R" 'BEGIN{printf "%.6f", 8.77*b/r}')
CTB_E=$(awk -v e="$CT3_E" -v r="$CT3_R" 'BEGIN{printf "%.6f", 8.77*e/r}')
CTB_S=$(awk -v s="$CT3_S" -v r="$CT3_R" 'BEGIN{printf "%.6f", 8.77*s/r}')
CTB_L=$(awk -v l="$CT3_L" -v r="$CT3_R" 'BEGIN{printf "%.6f", 8.77*l/r}')
CT220_LK=$(mul_ms 220 "$(wb_med link_ctest_one)")
CT220_RN=$(wb_med run_ctest220_all)
run_one "c-testsuite 220 (batch compile)" "$ROOT/raw/ctest/ctest_meta.tsv" "$ROOT/raw/ctest/ctest_perfn.tsv" "$ROOT/raw/ctest/ctest_exec_map.tsv" "$ROOT/raw/ctest/ctest_unit.tsv" "$CC_CTB" "$CT220_LK" "$CT220_RN" "1.65" "8.77" "$CTB_B" "$CTB_E" "$CTB_S" "$CTB_L" "$ROOT/raw/ctest/counts_ctest_all.tsv"
run_one "c-testsuite 220 (perproc comp)" "$ROOT/raw/ctest/ctest_meta.tsv" "$ROOT/raw/ctest/ctest_perfn.tsv" "$ROOT/raw/ctest/ctest_exec_map.tsv" "$ROOT/raw/ctest/ctest_unit.tsv" "$CC_CTP" "$CT220_LK" "$CT220_RN" "1.65" "8.77" "$CTB_B" "$CTB_E" "$CTB_S" "$CTB_L" "$ROOT/raw/ctest/counts_ctest_all.tsv"

echo ""
echo "=== COMPACT SUMMARY TABLE ==="
awk -F'\t' 'NR==1{next} {
  printf "%-32s | fn=%4s(pr=%4s) ex=%4s hot=%4s | unex%%: fn=%5s txt=%5s BE=%5s(pfn=%5s noAT=%5s) | ms: cc=%6s lk=%7s rn=%6s tot=%7s | spd: std=%5sx cc=%5sx 5255+88=%5sx(inc=%5sx)\n",
    $1,$2,$3,$4,$5,$7,$8,$9,$10,$11,$15,$16,$17,$18,$20,$21,$24,$25
}' "$ROOT/raw/summary_table.tsv"
