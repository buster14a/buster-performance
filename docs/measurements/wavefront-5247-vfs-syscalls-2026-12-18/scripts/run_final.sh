#!/usr/bin/env bash
set -euo pipefail

ROOT="$HOME/buster-fast-bench/5247-agy"
BIN="$ROOT/bin"
RAW="$ROOT/raw_final"
LOCKS="$ROOT/locks_final"
GATES_OUT="$ROOT/gates_final"
CLANG="/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
CTEST="$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
LUA_LIST="$HOME/buster-fast-bench/census-5271-5243-5233-fe/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/census-5271-5243-5233-fe/corpora/musl1336.list"
SHM="/dev/shm/wf5247_fin_$$"

mkdir -p "$BIN" "$RAW" "$LOCKS" "$GATES_OUT"

cleanup() {
    rm -rf "$SHM"
}
trap cleanup EXIT

run_locked() {
    local name="$1"
    local title="$2"
    local to_sec="$3"
    shift 3
    local host_file="$LOCKS/${name}.host.txt"
    local err_file="$LOCKS/${name}.exclusive.stderr"
    {
        echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
        uname -a
        echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo NA)"
        echo "cpu2_gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo NA)"
        echo "loadavg=$(cat /proc/loadavg)"
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
    } > "$host_file"
    EXCLUSIVE_OWNER="agy-5247" \
    EXCLUSIVE_TITLE="$title" \
    EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5247" \
    ~/buster-fast-bench/exclusive.sh timeout -k 5 "$to_sec" "$@" 2> >(tee "$err_file" >&2)
    {
        echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
        echo "loadavg=$(cat /proc/loadavg)"
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
    } >> "$host_file"
}

setup_corpus() {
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
            mapfile -t CORP_FILES < "$LUA_LIST"
            CORP_BYTES=$(stat -c%s "${CORP_FILES[@]}" | awk '{s+=$1} END{print s}')
            CORP_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
            ;;
        musl)
            CORP_SINGLE=0
            mapfile -t CORP_FILES < "$MUSL_LIST"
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
    esac
}

bin_for() {
    local c="$1" arm="$2" p="$3"
    if [ "$c" = "raddbg" ]; then
        echo "$BIN/cc_rad_${arm}_p${p}"
    else
        echo "$BIN/cc_${arm}_p${p}"
    fi
}

step_build_all() {
    "$CLANG" -O2 -Wall -Wextra -Werror "$ROOT/fresh_pair.c" -o "$BIN/fresh_pair" -lm
    "$CLANG" -O2 -Wall -Wextra -Werror "$ROOT/head/tools/wavefront/wf_gates.c" -o "$BIN/wf_gates" -lpthread
    "$CLANG" -O2 -Wall -Wextra -Werror "$ROOT/rad_head/tools/wavefront/wf_gates.c" -o "$BIN/wf_gates_rad" -lpthread
    "$CLANG" -O2 -Wall -Wextra -Werror "$ROOT/head/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm
    for p in 0 1040 2096; do
        "$CLANG" -O2 -DWF_PAD_BYTES=$p -c "$ROOT/head/tools/wavefront/wf_pad.c" -o "$BIN/pad_p$p.o"
    done
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
        -I"$ROOT/base/src" -c "$ROOT/base/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_base.o"
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
        -I"$ROOT/head/src" -c "$ROOT/head/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_head.o"
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
        -I"$ROOT/rad_base/src" -c "$ROOT/rad_base/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_rad_base.o"
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
        -I"$ROOT/rad_head/src" -c "$ROOT/rad_head/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_rad_head.o"
    for p in 0 1040 2096; do
        "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info \
            -Wl,-e,wf_cc_start "$BIN/pad_p$p.o" "$BIN/wf_cc_base.o" -o "$BIN/cc_base_p$p"
        "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info \
            -Wl,-e,wf_cc_start "$BIN/pad_p$p.o" "$BIN/wf_cc_head.o" -o "$BIN/cc_head_p$p"
        "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info \
            -Wl,-e,wf_cc_start "$BIN/pad_p$p.o" "$BIN/wf_cc_rad_base.o" -o "$BIN/cc_rad_base_p$p"
        "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info \
            -Wl,-e,wf_cc_start "$BIN/pad_p$p.o" "$BIN/wf_cc_rad_head.o" -o "$BIN/cc_rad_head_p$p"
        for arm in base head; do
            nm -n --defined-only "$BIN/cc_${arm}_p$p" | grep -E ' (wf_read_source|wf_write_elf|wf_open_elf|wf_elf_map|wf_pp_handle_include|wf_pp_push_fd|wf_vfs_ht|wf_pp_cur_dir|wf_pp_open_or_vfs|wf_lex_tile_core|wf_lower_tile|wf_encode_flush)$' \
                > "$RAW/nm_hot_${arm}_p${p}.txt" || true
        done
    done
    {
        for sec in .text.wf_hot_be .text.wf_hot_fe .text.wf_hot_enc .text.wf_warm_be .text.wf_warm_fe .text.wf_cold .text; do
            rm -f "$BIN/sec_base.bin" "$BIN/sec_head.bin"
            objcopy --dump-section "$sec=$BIN/sec_base.bin" "$BIN/wf_cc_base.o" 2>/dev/null || continue
            objcopy --dump-section "$sec=$BIN/sec_head.bin" "$BIN/wf_cc_head.o" 2>/dev/null || continue
            [ -f "$BIN/sec_base.bin" ] && [ -f "$BIN/sec_head.bin" ] || continue
            sb=$(stat -c%s "$BIN/sec_base.bin")
            sh=$(stat -c%s "$BIN/sec_head.bin")
            if cmp -s "$BIN/sec_base.bin" "$BIN/sec_head.bin"; then eq=BYTE_IDENTICAL; else eq=CHANGED; fi
            printf '%-18s base=%7d head=%7d delta=%+7d %s\n' "$sec" "$sb" "$sh" $((sh - sb)) "$eq"
        done
        rm -f "$BIN/sec_base.bin" "$BIN/sec_head.bin"
    } > "$RAW/section_compare.txt"
    cat "$RAW/section_compare.txt"
    sha256sum "$BIN"/cc_*_p* "$BIN/wf_gates" "$BIN/wf_gates_rad" "$BIN/wf_bench" "$BIN/fresh_pair" > "$RAW/binaries.sha256"
    echo "BUILD_FINAL_OK"
}

step_gate_main() {
    local g="$1"
    "$BIN/wf_gates" --repo "$ROOT/head" --tmp "$ROOT/gates_final_tmp" --keep-tmp \
        --corpus "$CORP" --ctest "$CTEST" --lua "$LUA_SRC" --lua-scripts "$LUA_SCRIPTS" \
        --rad "$RAD_ROOT" --clang "$CLANG" --only "$g" 2>&1 | tee "$GATES_OUT/gate_${g}.log"
}

step_gate_pre5432() {
    local g="$1"
    "$BIN/wf_gates_rad" --repo "$ROOT/rad_head" --tmp "$ROOT/gates_rad_tmp" --keep-tmp \
        --corpus "$CORP" --ctest "$CTEST" --lua "$LUA_SRC" --lua-scripts "$LUA_SCRIPTS" \
        --rad "$RAD_ROOT" --clang "$CLANG" --only "$g" 2>&1 | tee "$GATES_OUT/gate_pre5432_${g}.log"
}

step_obj_identity() {
    rm -rf "$SHM"
    mkdir -p "$SHM"/{base_fresh,head_fresh,head_over}/{lua,musl}
    printf 'corpus\tpair_commits\tmode\tmatched\ttotal\tsha256_match\n' > "$RAW/obj_identity.tsv"
    local grand_match=0
    local grand_total=0
    for c in sqlite3 shell radbin lnk raddbg; do
        setup_corpus "$c"
        local bbin hbin pc
        bbin=$(bin_for "$c" base 0)
        hbin=$(bin_for "$c" head 0)
        pc=$([ "$c" = "raddbg" ] && echo "39565da..7d5e327(pre-#5453)" || echo "19eb955..ead284e")
        (cd "$CORP_CWD" && "$bbin" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM/base_fresh/${c}.o")
        (cd "$CORP_CWD" && "$hbin" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM/head_fresh/${c}.o")
        cp "$SHM/base_fresh/${c}.o" "$SHM/head_over/${c}.o"
        (cd "$CORP_CWD" && "$hbin" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM/head_over/${c}.o")
        local sb shf sho mf=0 mo=0
        sb=$(sha256sum "$SHM/base_fresh/${c}.o" | awk '{print $1}')
        shf=$(sha256sum "$SHM/head_fresh/${c}.o" | awk '{print $1}')
        sho=$(sha256sum "$SHM/head_over/${c}.o" | awk '{print $1}')
        [ "$sb" = "$shf" ] && mf=1
        [ "$sb" = "$sho" ] && mo=1
        printf '%s\t%s\tfresh\t%d\t1\t%s\n' "$c" "$pc" "$mf" "$([ $mf -eq 1 ] && echo EXACT || echo MISMATCH)" >> "$RAW/obj_identity.tsv"
        printf '%s\t%s\toverwrite\t%d\t1\t%s\n' "$c" "$pc" "$mo" "$([ $mo -eq 1 ] && echo EXACT || echo MISMATCH)" >> "$RAW/obj_identity.tsv"
        grand_match=$((grand_match + mf))
        grand_total=$((grand_total + 1))
        [ "$mf" -eq 1 ] && [ "$mo" -eq 1 ] || { echo "FAIL: SHA256 mismatch on $c" >&2; return 1; }
    done
    for c in lua musl; do
        setup_corpus "$c"
        (cd "$SHM/base_fresh/$c" && "$BIN/cc_base_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        (cd "$SHM/head_fresh/$c" && "$BIN/cc_head_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        cp "$SHM/base_fresh/$c"/*.o "$SHM/head_over/$c/"
        (cd "$SHM/head_over/$c" && "$BIN/cc_head_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        (cd "$SHM/base_fresh/$c" && sha256sum *.o | sort) > "$SHM/${c}_base.sha"
        (cd "$SHM/head_fresh/$c" && sha256sum *.o | sort) > "$SHM/${c}_head_fresh.sha"
        (cd "$SHM/head_over/$c" && sha256sum *.o | sort) > "$SHM/${c}_head_over.sha"
        local tot mf mo
        tot=$(wc -l < "$SHM/${c}_base.sha")
        mf=$(comm -12 "$SHM/${c}_base.sha" "$SHM/${c}_head_fresh.sha" | wc -l)
        mo=$(comm -12 "$SHM/${c}_base.sha" "$SHM/${c}_head_over.sha" | wc -l)
        printf '%s\t19eb955..ead284e\tfresh\t%d\t%d\t%s\n' "$c" "$mf" "$tot" "$([ "$mf" -eq "$tot" ] && echo EXACT || echo MISMATCH)" >> "$RAW/obj_identity.tsv"
        printf '%s\t19eb955..ead284e\toverwrite\t%d\t%d\t%s\n' "$c" "$mo" "$tot" "$([ "$mo" -eq "$tot" ] && echo EXACT || echo MISMATCH)" >> "$RAW/obj_identity.tsv"
        grand_match=$((grand_match + mf))
        grand_total=$((grand_total + tot))
        [ "$mf" -eq "$tot" ] && [ "$mo" -eq "$tot" ] || { echo "FAIL: SHA256 mismatch on $c" >&2; return 1; }
    done
    echo "TOTAL_IDENTITY: $grand_match/$grand_total (fresh AND overwrite)"
    cat "$RAW/obj_identity.tsv"
    rm -rf "$SHM"
}

step_strace() {
    rm -rf "$SHM" && mkdir -p "$SHM"
    for c in musl lua raddbg lnk radbin; do
        setup_corpus "$c"
        for mode in fresh overwrite; do
            if [ "$c" != "musl" ] && [ "$c" != "lua" ] && [ "$c" != "raddbg" ] && [ "$mode" = "overwrite" ]; then
                continue
            fi
            for arm in base head; do
                local b outdir="$SHM/st_${c}_${mode}_${arm}"
                b=$(bin_for "$c" "$arm" 0)
                rm -rf "$outdir" && mkdir -p "$outdir"
                if [ "$CORP_SINGLE" = "1" ]; then
                    if [ "$mode" = "overwrite" ]; then
                        (cd "$CORP_CWD" && "$b" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$outdir/${c}.o")
                    fi
                    (cd "$CORP_CWD" && strace -c -S calls "$b" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$outdir/${c}.o") 2> "$RAW/strace_${c}_${mode}_${arm}.txt"
                else
                    if [ "$mode" = "overwrite" ]; then
                        (cd "$outdir" && "$b" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
                    fi
                    (cd "$outdir" && strace -c -S calls "$b" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}") 2> "$RAW/strace_${c}_${mode}_${arm}.txt"
                fi
                rm -rf "$outdir"
            done
        done
    done
    echo "STRACE_FINAL_OK"
    rm -rf "$SHM"
}

step_perf_batch() {
    rm -rf "$SHM" && mkdir -p "$SHM"
    local ev="cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults"
    for c in musl lua; do
        setup_corpus "$c"
        for arm in base head; do
            : > "$RAW/perf_${c}_fresh_${arm}.jsonl"
            for r in 1 2 3 4 5; do
                local fd="$SHM/pf_${c}_${arm}_${r}"
                rm -rf "$fd" && mkdir -p "$fd"
                (cd "$fd" && taskset -c 2 perf stat -j -e "$ev" "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}") 2>> "$RAW/perf_${c}_fresh_${arm}.jsonl"
                rm -rf "$fd"
            done
            local od="$SHM/po_${c}_${arm}"
            rm -rf "$od" && mkdir -p "$od"
            (cd "$od" && "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
            (cd "$od" && taskset -c 2 perf stat -j -r 5 -e "$ev" "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}") 2> "$RAW/perf_${c}_overwrite_${arm}.jsonl"
            rm -rf "$od"
        done
    done
    echo "PERF_BATCH_OK"
    rm -rf "$SHM"
}

step_perf_single() {
    rm -rf "$SHM" && mkdir -p "$SHM"
    local ev="cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults"
    for c in sqlite3 shell radbin lnk raddbg; do
        setup_corpus "$c"
        for arm in base head; do
            local b out="$SHM/${c}_${arm}.o"
            b=$(bin_for "$c" "$arm" 0)
            (cd "$CORP_CWD" && "$b" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$out")
            (cd "$CORP_CWD" && taskset -c 2 perf stat -j -r 5 -e "$ev" "$b" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$out") 2> "$RAW/perf_${c}_overwrite_${arm}.jsonl"
            rm -f "$out"
        done
    done
    echo "PERF_SINGLE_OK"
    rm -rf "$SHM"
}

step_pair_fresh() {
    local c="$1"
    setup_corpus "$c"
    rm -rf "$SHM" && mkdir -p "$SHM"
    : > "$RAW/pair_${c}_fresh.summary.txt"
    for p in 0 1040 2096; do
        echo "=== corpus=${c}_fresh pad=$p ===" >> "$RAW/pair_${c}_fresh.summary.txt"
        "$BIN/fresh_pair" --cpu 2 --reps 21 --repeat 2 --bytes "$CORP_BYTES" --shm "$SHM/fp" \
            --raw "$RAW/pair_${c}_fresh_p${p}.raw" -- \
            base "$(bin_for "$c" base "$p")" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" ::: \
            head "$(bin_for "$c" head "$p")" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" \
            >> "$RAW/pair_${c}_fresh.summary.txt"
    done
    cat "$RAW/pair_${c}_fresh.summary.txt"
    rm -rf "$SHM"
}

step_pair_overwrite() {
    local c="$1"
    setup_corpus "$c"
    rm -rf "$SHM" && mkdir -p "$SHM/out"
    : > "$RAW/pair_${c}_overwrite.summary.txt"
    for p in 0 1040 2096; do
        echo "=== corpus=${c}_overwrite pad=$p ===" >> "$RAW/pair_${c}_overwrite.summary.txt"
        local bb hb
        bb=$(bin_for "$c" base "$p")
        hb=$(bin_for "$c" head "$p")
        if [ "$CORP_SINGLE" = "1" ]; then
            "$BIN/wf_bench" --cpu 2 --reps 21 --bytes "$CORP_BYTES" --pair --raw "$RAW/pair_${c}_overwrite_p${p}.raw" -C "$CORP_CWD" -- \
                base "$bb" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM/out/${c}_base.o" ::: \
                head "$hb" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM/out/${c}_head.o" \
                >> "$RAW/pair_${c}_overwrite.summary.txt"
        else
            "$BIN/wf_bench" --cpu 2 --reps 21 --bytes "$CORP_BYTES" --pair --raw "$RAW/pair_${c}_overwrite_p${p}.raw" -C "$SHM/out" -- \
                base "$bb" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" ::: \
                head "$hb" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" \
                >> "$RAW/pair_${c}_overwrite.summary.txt"
        fi
    done
    cat "$RAW/pair_${c}_overwrite.summary.txt"
    rm -rf "$SHM"
}

if [ "${1:-}" = "--step" ]; then
    shift
    "$@"
    exit 0
fi

SELF="$(realpath "$0")"
rm -rf "$RAW" "$LOCKS" "$GATES_OUT" "$ROOT/gates_final_tmp" "$ROOT/gates_rad_tmp"
mkdir -p "$RAW" "$LOCKS" "$GATES_OUT" "$ROOT/gates_final_tmp" "$ROOT/gates_rad_tmp"

run_locked "build_final" "wf #5247 final build 3-pad (19eb955..ead284e + pre-#5453 raddbg)" 180 "$SELF" --step step_build_all
for g in build self ctest sqlite lua musl san; do
    run_locked "gate_$g" "wf #5247 gate on 19eb955+ead284e: $g" 300 "$SELF" --step step_gate_main "$g"
done
rm -rf "$ROOT/gates_final_tmp"
for g in build tile rad; do
    run_locked "gate_pre5432_$g" "wf #5247 pre-#5453 gate on 39565da+7d5e327: $g" 300 "$SELF" --step step_gate_pre5432 "$g"
done
rm -rf "$ROOT/gates_rad_tmp"
run_locked "obj_identity" "wf #5247 1374-obj SHA-256 identity (fresh+overwrite)" 180 "$SELF" --step step_obj_identity
run_locked "strace" "wf #5247 strace -c syscall table (base vs head)" 180 "$SELF" --step step_strace
run_locked "perf_batch" "wf #5247 perf stat -j -r 5 musl+lua (fresh+overwrite)" 180 "$SELF" --step step_perf_batch
run_locked "perf_single" "wf #5247 perf stat -j -r 5 sqlite3+shell+rad" 180 "$SELF" --step step_perf_single
run_locked "pair_musl_fresh" "wf #5247 3-pad paired A/B: musl fresh (21 reps)" 180 "$SELF" --step step_pair_fresh musl
run_locked "pair_musl_overwrite" "wf #5247 3-pad paired A/B: musl overwrite (21 reps)" 180 "$SELF" --step step_pair_overwrite musl
run_locked "pair_lua_fresh" "wf #5247 3-pad paired A/B: lua fresh (21 reps)" 180 "$SELF" --step step_pair_fresh lua
run_locked "pair_lua_overwrite" "wf #5247 3-pad paired A/B: lua overwrite (21 reps)" 180 "$SELF" --step step_pair_overwrite lua
for c in sqlite3 shell radbin lnk raddbg; do
    run_locked "pair_${c}" "wf #5247 3-pad paired A/B: ${c} (21 reps)" 180 "$SELF" --step step_pair_overwrite "$c"
done
echo "=== FINAL_SUITE_COMPLETE ==="
