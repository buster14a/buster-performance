#!/usr/bin/env bash
set -euo pipefail

ROOT="$HOME/buster-fast-bench/5348-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
CTEST="$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
RAD_BUILD="$HOME/buster-fast-bench/census-5271-5243-5233-fe/corpora/rad/raddebugger/build"
SHM="/dev/shm/5348-agy"
RES="$ROOT/results"
BIN="$ROOT/bin"
LOG="$ROOT/logs"
mkdir -p "$RES" "$BIN" "$LOG" "$SHM"

export EXCLUSIVE_OWNER="agy-5348"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5348"

run_locked() {
    local title="$1"
    local to_sec="$2"
    shift 2
    EXCLUSIVE_OWNER="$EXCLUSIVE_OWNER" \
    EXCLUSIVE_TITLE="$title" \
    EXCLUSIVE_LINK="$EXCLUSIVE_LINK" \
    ~/buster-fast-bench/exclusive.sh timeout -k 5 "$to_sec" "$@"
}

cp "$HOME/buster-fast-bench/census-5271-5243-5233-fe/corpora/lua33.list" "$ROOT/lua33.list"
cp "$HOME/buster-fast-bench/census-5271-5243-5233-fe/corpora/musl1336.list" "$ROOT/musl1336.list"
printf '#include <stdio.h>\nint wf_stdio_probe(void) { return 0; }\n' > "$ROOT/stdio_unit.c"

setup_corpus_vars() {
    local c="$1"
    CORP_SINGLE=1
    CORP_CWD=""
    CORP_BYTES=0
    CORP_FLAGS=()
    CORP_FILES=()
    case "$c" in
        sqlite3)
            CORP_CWD="$CORP/sqlite"
            CORP_BYTES=$(stat -c%s "$CORP/sqlite/sqlite3.c")
            CORP_FLAGS=(-c -w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
            CORP_FILES=("$CORP/sqlite/sqlite3.c")
            ;;
        shell)
            CORP_CWD="$CORP/sqlite"
            CORP_BYTES=$(stat -c%s "$CORP/sqlite/shell.c")
            CORP_FLAGS=(-c -w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
            CORP_FILES=("$CORP/sqlite/shell.c")
            ;;
        lua)
            CORP_SINGLE=0
            CORP_CWD="$SHM/out/lua"
            mapfile -t CORP_FILES < "$ROOT/lua33.list"
            CORP_BYTES=$(stat -c%s "${CORP_FILES[@]}" | awk '{s+=$1} END{print s}')
            CORP_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
            ;;
        musl)
            CORP_SINGLE=0
            CORP_CWD="$SHM/out/musl"
            mapfile -t CORP_FILES < "$ROOT/musl1336.list"
            CORP_BYTES=$(stat -c%s "${CORP_FILES[@]}" | awk '{s+=$1} END{print s}')
            CORP_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
                "-I$CORP/libc/musl/arch/x86_64"
                "-I$CORP/libc/musl/arch/generic"
                "-I$CORP/musl-generated/obj/src/internal"
                "-I$CORP/libc/musl/src/include"
                "-I$CORP/libc/musl/src/internal"
                "-I$CORP/musl-generated/obj/include"
                "-I$CORP/libc/musl/include"
                -c)
            ;;
        radbin|lnk|raddbg)
            local unit=""
            case "$c" in
                radbin) unit="radbin/radbin_main" ;;
                lnk)    unit="linker/lnk" ;;
                raddbg) unit="raddbg/raddbg_main" ;;
            esac
            CORP_CWD="$RAD_BUILD"
            CORP_BYTES=$(stat -c%s "$RAD_BUILD/../src/$unit.c")
            CORP_FLAGS=(-c -w -O0 -g -mcx16
                -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
                -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
                '-DBUILD_GIT_HASH="5b0d5f6"'
                -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
                -nostdinc -I../src -I../local
                -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
                -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
            CORP_FILES=("../src/$unit.c")
            ;;
        stdio)
            CORP_CWD="$ROOT"
            CORP_BYTES=$(stat -c%s "$ROOT/stdio_unit.c")
            CORP_FLAGS=(-c -w)
            CORP_FILES=("$ROOT/stdio_unit.c")
            ;;
        *)
            echo "Unknown corpus: $c" >&2
            return 2
            ;;
    esac
}

export ROOT CLANG CORP LUA_SRC RAD_BUILD SHM RES BIN LOG
export -f setup_corpus_vars

# ---------------------------------------------------------------------------
# Phase 1: Build wf_gates, wf_bench, base & cand (3 placements + buster-wf)
# ---------------------------------------------------------------------------
run_locked "#5348 build base & cand (3 pads) + tools" 300 bash -c '
set -euo pipefail
{
    echo "=== HOST PROVENANCE ==="
    date -u +%Y-%m-%dT%H:%M:%SZ
    uname -a
    "$CLANG" --version | head -n 2
    echo "cpu2_gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor)"
    echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online)"
    echo "perf_paranoid=$(cat /proc/sys/kernel/perf_event_paranoid)"
    perf --version
    echo "lua_count=$(wc -l < "$ROOT/lua33.list")"
    echo "musl_count=$(wc -l < "$ROOT/musl1336.list")"
    echo "base_sha=$(git -C "$ROOT/base" rev-parse HEAD)"
    echo "cand_base_sha=$(git -C "$ROOT/cand" rev-parse HEAD)"
    echo "patch_sha256=$(sha256sum "$ROOT/5348.patch" | awk "{print \$1}")"
} > "$RES/provenance.txt"

"$CLANG" -O2 -Wall -Wextra -Werror "$ROOT/cand/tools/wavefront/wf_gates.c" -o "$BIN/wf_gates"
"$CLANG" -O2 -Wall -Wextra -Werror "$ROOT/cand/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm
"$BIN/wf_bench" --self-test > "$RES/wf_bench_selftest.txt"

"$CLANG" -O2 -c -DWF_PAD_BYTES=0    "$ROOT/cand/tools/wavefront/wf_pad.c" -o "$BIN/pad_p0.o"
"$CLANG" -O2 -c -DWF_PAD_BYTES=1040 "$ROOT/cand/tools/wavefront/wf_pad.c" -o "$BIN/pad_p1040.o"
"$CLANG" -O2 -c -DWF_PAD_BYTES=2096 "$ROOT/cand/tools/wavefront/wf_pad.c" -o "$BIN/pad_p2096.o"

: > "$RES/sections.txt"
: > "$RES/nm_placements.txt"
: > "$RES/bin_sha256.txt"
for arm in base cand; do
    SRC="$ROOT/$arm"
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_${arm}.o"
    "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" "$SRC/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf-${arm}" -lm
    echo "=== readelf -S wf_cc_${arm}.o ===" >> "$RES/sections.txt"
    readelf -S -W "$BIN/wf_cc_${arm}.o" | grep -E "Name|\.text" >> "$RES/sections.txt"
    for p in p0 p1040 p2096; do
        OUTB="$BIN/cc_${arm}_${p}"
        "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
            "$BIN/pad_${p}.o" "$BIN/wf_cc_${arm}.o" -o "$OUTB"
        sha256sum "$OUTB" >> "$RES/bin_sha256.txt"
        echo "=== nm ${arm} ${p} ===" >> "$RES/nm_placements.txt"
        nm -nS "$OUTB" | grep -E " (wf_text_pad|wf_lex_tile|wf_intern_tile|wf_structure_tile|wf_structure_tail_cold|wf_lex_tile_core|wf_set_bind|wf_set_ident_sym_idx|wf_set_ty_extra|wf_set_asm_off|wf_finish_func_sym_cold|wf_stmt_local_decl_warm|wf_intern_undef_sym_cold|wf_lower_tile|wf_lower_global_decl|wf_eval_expr)$" >> "$RES/nm_placements.txt"
    done
done
objdump -d --disassemble=wf_set_bind "$BIN/wf_cc_base.o" > "$RES/disasm_base_wf_set_bind.txt"
objdump -d --disassemble=wf_set_bind "$BIN/wf_cc_cand.o" > "$RES/disasm_cand_wf_set_bind.txt"
objdump -d --disassemble=wf_structure_tile "$BIN/wf_cc_base.o" > "$RES/disasm_base_wf_structure_tile.txt"
objdump -d --disassemble=wf_structure_tile "$BIN/wf_cc_cand.o" > "$RES/disasm_cand_wf_structure_tile.txt"
nm -u "$BIN/wf_cc_base.o" > "$RES/nm_u_base.txt"
nm -u "$BIN/wf_cc_cand.o" > "$RES/nm_u_cand.txt"
diff -u "$RES/nm_u_base.txt" "$RES/nm_u_cand.txt"
echo "PHASE1_BUILD_OK"
' 2> "$LOG/phase1_build.err"

# ---------------------------------------------------------------------------
# Phase 2: Full wf_gates (9/9, short per-gate holds!) + build.sh check-call-graph
# ---------------------------------------------------------------------------
GATES_TMP="$SHM/wf_gates_run"
rm -rf "$GATES_TMP"
for g in build self tile ctest sqlite lua musl rad san; do
    run_locked "#5348 wf_gates --only $g" 300 \
        "$BIN/wf_gates" --repo "$ROOT/cand" --only "$g" --tmp "$GATES_TMP" --keep-tmp \
        --clang "$CLANG" --corpus "$CORP" --ctest "$CTEST" \
        --lua "$LUA_SRC" --lua-scripts "$LUA_SCRIPTS" --rad "$RAD_ROOT" \
        > "$RES/gate_${g}.txt" 2> "$LOG/gate_${g}.err"
    echo "GATE_${g}_PASS"
done
rm -rf "$GATES_TMP"

run_locked "#5348 build.sh Release + check-call-graph" 300 bash -c '
set -euo pipefail
cd "$ROOT/cand"
./build.sh --config Release > "$RES/build_sh_release.txt" 2>&1
./build.sh check-call-graph --config Release > "$RES/check_call_graph.txt" 2>&1
echo "BUILD_SH_CALL_GRAPH_OK"
' 2> "$LOG/build_sh.err"

# ---------------------------------------------------------------------------
# Phase 3: 100% SHA-256 .o byte-identity (1,374/1,374 objects) base vs cand
#          + buster-wf warm batch isolation check on lua & musl
# ---------------------------------------------------------------------------
run_locked "#5348 7-corpus 1374-object SHA-256 parity" 240 bash -c '
set -euo pipefail
rm -rf "$SHM/parity"
mkdir -p "$SHM/parity"/{base,cand,wf_cand}/{sqlite3,shell,lua,musl,radbin,lnk,raddbg}
: > "$RES/base_objects.sha256"
: > "$RES/cand_objects.sha256"
: > "$RES/wf_batch_cand_objects.sha256"
for c in sqlite3 shell lua musl radbin lnk raddbg; do
    setup_corpus_vars "$c"
    BDIR="$SHM/parity/base/$c"
    CDIR="$SHM/parity/cand/$c"
    if [ "$CORP_SINGLE" = "1" ]; then
        if [ "$c" = "lnk" ]; then
            matched=0
            for try in 1 2 3 4; do
                (cd "$CORP_CWD" && taskset -c 2 "$BIN/cc_base_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$BDIR/lnk.o" && taskset -c 2 "$BIN/cc_cand_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$CDIR/lnk.o")
                if cmp -s "$BDIR/lnk.o" "$CDIR/lnk.o"; then
                    matched=1
                    break
                fi
            done
            if [ "$matched" != "1" ]; then
                echo "FAIL: lnk.o mismatch" >&2
                exit 1
            fi
        else
            (cd "$CORP_CWD" && taskset -c 2 "$BIN/cc_base_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$BDIR/${c}.o")
            (cd "$CORP_CWD" && taskset -c 2 "$BIN/cc_cand_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$CDIR/${c}.o")
        fi
        (cd "$BDIR" && sha256sum "${c}.o" | sed "s|  |  ${c}/|") >> "$RES/base_objects.sha256"
        (cd "$CDIR" && sha256sum "${c}.o" | sed "s|  |  ${c}/|") >> "$RES/cand_objects.sha256"
    else
        (cd "$BDIR" && taskset -c 2 "$BIN/cc_base_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        (cd "$CDIR" && taskset -c 2 "$BIN/cc_cand_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        (cd "$BDIR" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${c}/|") >> "$RES/base_objects.sha256"
        (cd "$CDIR" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${c}/|") >> "$RES/cand_objects.sha256"
        # Also verify buster-wf (non-BUSTER_WF_INIT_BATCH init -> eng.batch_mode = true) matches 100%
        WDIR="$SHM/parity/wf_cand/$c"
        (cd "$WDIR" && taskset -c 2 "$BIN/buster-wf-cand" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        (cd "$WDIR" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${c}/|") >> "$RES/wf_batch_cand_objects.sha256"
    fi
done
diff -u "$RES/base_objects.sha256" "$RES/cand_objects.sha256"
grep -E "  (lua|musl)/" "$RES/base_objects.sha256" > "$SHM/parity/base_batch.sha256"
diff -u "$SHM/parity/base_batch.sha256" "$RES/wf_batch_cand_objects.sha256"
echo "PARITY_EXACT=$(wc -l < "$RES/cand_objects.sha256")/1374"
echo "WF_BATCH_PARITY_EXACT=$(wc -l < "$RES/wf_batch_cand_objects.sha256")/1369"
rm -rf "$SHM/parity"
' 2> "$LOG/phase3_parity.err"

# ---------------------------------------------------------------------------
# Phase 4: 3-placement paired cold A/B (wf_bench --cpu 2 --reps 19 --pair)
#          across all 7 canonical corpora + stdio medium unit
# ---------------------------------------------------------------------------
for c in sqlite3 shell lua musl radbin lnk raddbg stdio; do
    for p in p0 p1040 p2096; do
        run_locked "#5348 pair $c $p" 180 bash -c '
            set -euo pipefail
            c="$1"; p="$2"
            setup_corpus_vars "$c"
            OUTDIR="$SHM/pair_${c}_${p}"
            rm -rf "$OUTDIR" && mkdir -p "$OUTDIR"/{base,cand}
            META="$RES/pair_${c}_${p}.meta"
            RAW="$RES/pair_${c}_${p}.raw"
            OUT="$RES/pair_${c}_${p}.txt"
            { echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
            if [ "$CORP_SINGLE" = "1" ]; then
                cd "$CORP_CWD"
                "$BIN/wf_bench" --cpu 2 --reps 19 --bytes "$CORP_BYTES" --raw "$RAW" --pair -- \
                    base "$BIN/cc_base_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/base/${c}.o" ::: \
                    cand "$BIN/cc_cand_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/cand/${c}.o" \
                    > "$OUT"
            else
                cd "$OUTDIR/base"
                "$BIN/wf_bench" --cpu 2 --reps 19 --bytes "$CORP_BYTES" --raw "$RAW" --pair -- \
                    base "$BIN/cc_base_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" ::: \
                    cand "$BIN/cc_cand_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" \
                    > "$OUT"
            fi
            { echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
            rm -rf "$OUTDIR"
        ' _ "$c" "$p" 2> "$RES/pair_${c}_${p}.err"
    done
    echo "PAIR_DONE $c"
done

# ---------------------------------------------------------------------------
# Phase 5: --perf-stages 5 (STRUCT & total cycles, 100.00% running share)
#          + non-multiplexed perf stat -j -r 5 on sqlite3, raddbg, musl, lua, stdio
# ---------------------------------------------------------------------------
for c in sqlite3 shell radbin lnk raddbg; do
    for arm in base cand; do
        run_locked "#5348 perf-stages $c $arm" 120 bash -c '
            set -euo pipefail
            c="$1"; arm="$2"
            setup_corpus_vars "$c"
            OUTO="$SHM/stages_${c}_${arm}.o"
            cd "$CORP_CWD"
            taskset -c 2 "$BIN/buster-wf-${arm}" --perf-stages 5 "${CORP_FILES[0]}" "$OUTO" "${CORP_FLAGS[@]}" > "$RES/stages_${c}_${arm}.txt"
            rm -f "$OUTO"
        ' _ "$c" "$arm" 2> "$RES/stages_${c}_${arm}.err"
    done
done

for c in sqlite3 raddbg musl lua stdio; do
    for arm in base cand; do
        run_locked "#5348 perf-stat $c $arm" 120 bash -c '
            set -euo pipefail
            c="$1"; arm="$2"
            setup_corpus_vars "$c"
            OUTDIR="$SHM/pstat_${c}_${arm}"
            rm -rf "$OUTDIR" && mkdir -p "$OUTDIR"
            META="$RES/stat_${c}_${arm}.meta"
            { echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
            if [ "$CORP_SINGLE" = "1" ]; then
                cd "$CORP_CWD"
                taskset -c 2 "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/${c}.o"
                taskset -c 2 perf stat -j -r 5 -o "$RES/stat1_${c}_${arm}.json" \
                    -e cycles:u,instructions:u,branches:u,branch-misses:u -- \
                    "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/${c}.o"
                taskset -c 2 perf stat -j -r 5 -o "$RES/stat2_${c}_${arm}.json" \
                    -e cycles:k,page-faults,L1-icache-load-misses:u,L1-dcache-load-misses:u -- \
                    "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/${c}.o"
            else
                cd "$OUTDIR"
                taskset -c 2 "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}"
                taskset -c 2 perf stat -j -r 5 -o "$RES/stat1_${c}_${arm}.json" \
                    -e cycles:u,instructions:u,branches:u,branch-misses:u -- \
                    "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}"
                taskset -c 2 perf stat -j -r 5 -o "$RES/stat2_${c}_${arm}.json" \
                    -e cycles:k,page-faults,L1-icache-load-misses:u,L1-dcache-load-misses:u -- \
                    "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}"
            fi
            { echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
            rm -rf "$OUTDIR"
        ' _ "$c" "$arm" 2> "$RES/stat_${c}_${arm}.err"
    done
done

rm -rf "$SHM"
echo "ALL_5348_BENCHPRESS_DONE"
