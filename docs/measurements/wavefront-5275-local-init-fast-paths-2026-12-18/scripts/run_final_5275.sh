#!/usr/bin/env bash
set -euo pipefail

ROOT="$HOME/buster-fast-bench/5275-agy"
BENCH="$ROOT/bench"
BIN="$BENCH/bin"
RAW="$BENCH/raw"
LOCKS="$BENCH/locks"
GATES_OUT="$BENCH/gates"
CLANG="/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
CTEST="$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
LUA_LIST="$HOME/buster-fast-bench/census-5271-5243-5233-fe/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/census-5271-5243-5233-fe/corpora/musl1336.list"
SPEEDTEST_C="$HOME/buster-fast-bench/census-5321-5287/corpora/speedtest1.c"
WF_GATES="$ROOT/wf_gates"
WF_BENCH="$ROOT/wf_bench"
SHM="/dev/shm/wf5275_final"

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
        ps -eo pid,pcpu,comm --sort=-pcpu | head -n 10
    } > "$host_file"
    EXCLUSIVE_OWNER="agy-5275" \
    EXCLUSIVE_TITLE="$title" \
    EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5275" \
    ~/buster-fast-bench/exclusive.sh timeout -k 5 "$to_sec" "$@" 2> >(tee "$err_file" >&2)
    {
        echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
        echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo NA)"
        echo "cpu2_gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo NA)"
        echo "loadavg=$(cat /proc/loadavg)"
    } >> "$host_file"
}

setup_corpus() {
    local c="$1"
    CORP_SINGLE=1
    CORP_CWD=""
    CORP_BYTES=0
    CORP_FLAGS=()
    CORP_FILES=()
    STAGE_FLAGS=()
    case "$c" in
        sqlite3)
            CORP_CWD="$CORP/sqlite"
            CORP_BYTES=$(stat -c%s "$CORP/sqlite/sqlite3.c")
            CORP_FLAGS=(-c -w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
            STAGE_FLAGS=("-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
            CORP_FILES=("$CORP/sqlite/sqlite3.c")
            ;;
        shell)
            CORP_CWD="$CORP/sqlite"
            CORP_BYTES=$(stat -c%s "$CORP/sqlite/shell.c")
            CORP_FLAGS=(-c -w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
            STAGE_FLAGS=("-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
            CORP_FILES=("$CORP/sqlite/shell.c")
            ;;
        lua)
            CORP_SINGLE=0
            CORP_CWD="$SHM/lua"
            mapfile -t CORP_FILES < "$LUA_LIST"
            CORP_BYTES=$(stat -c%s "${CORP_FILES[@]}" | awk '{s+=$1} END{print s}')
            CORP_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
            ;;
        musl)
            CORP_SINGLE=0
            CORP_CWD="$SHM/musl"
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
            STAGE_FLAGS=(-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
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

step_gate() {
    local g="$1"
    local extra="${2:-}"
    local args=(--repo "$ROOT/head" --tmp "$ROOT/gates_tmp" --corpus "$CORP" --ctest "$CTEST" --lua "$LUA_SRC" --lua-scripts "$LUA_SCRIPTS" --rad "$RAD_ROOT" --clang "$CLANG" --only "$g")
    local log="$GATES_OUT/gate_${g}.log"
    if [ -n "$extra" ]; then
        args+=(--linker "$extra")
        log="$GATES_OUT/gate_${g}_${extra}.log"
    fi
    "$WF_GATES" "${args[@]}" 2>&1 | tee "$log"
}

step_extra_checks() {
    rm -rf "$SHM" && mkdir -p "$SHM"
    # EvEmpty { 0 } refusal (#5375)
    printf 'typedef struct {} EvEmpty;\nint main(void) { EvEmpty a[2] = { 0 }; return (int)sizeof(a); }\n' > "$SHM/ev_empty.c"
    if "$ROOT/gates_tmp/buster-wf-cc" -c "$SHM/ev_empty.c" -o "$SHM/ev_empty.o" >/dev/null 2>&1; then
        echo "FAIL: EvEmpty { 0 } was not refused!" >&2
        return 1
    fi
    echo "PASS: EvEmpty a[2] = { 0 } properly refused" | tee "$GATES_OUT/extra_checks.log"
    # ld.lld link+run parity on local_init
    "$ROOT/gates_tmp/buster-wf-cc" -c "$ROOT/head/tests/wavefront/values/local_init.c" -o "$SHM/local_init.o"
    "$CLANG" -O0 -c "$ROOT/head/tests/wavefront/values/local_init_main.c" -o "$SHM/local_init_main.o"
    "$CLANG" -fuse-ld=lld -no-pie "$SHM/local_init.o" "$SHM/local_init_main.o" -o "$SHM/li_wf_lld"
    "$CLANG" -O0 -fuse-ld=lld -no-pie "$ROOT/head/tests/wavefront/values/local_init.c" "$ROOT/head/tests/wavefront/values/local_init_main.c" -o "$SHM/li_ref_lld"
    diff -u <("$SHM/li_ref_lld") <("$SHM/li_wf_lld")
    echo "PASS: ld.lld local_init byte-equal vs clang -O0" | tee -a "$GATES_OUT/extra_checks.log"
    rm -rf "$SHM"
}

step_build_head() {
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
        -I"$ROOT/head/src" -c "$ROOT/head/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_head.o"
    for p in 0 1040 2096; do
        "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info \
            -Wl,-e,wf_cc_start "$BIN/pad_p$p.o" "$BIN/wf_cc_head.o" -o "$BIN/cc_head_p$p"
    done
    "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
        -I"$ROOT/head/src" "$ROOT/head/tools/wavefront/wf_driver.c" -o "$BIN/wf_head" -lm
    {
        for sec in .text.wf_hot_be .text.wf_hot_fe .text.wf_hot_enc .text.wf_warm_be .text.wf_warm_fe .text.wf_cold .text .text.unlikely.; do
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
    nm -n --defined-only "$BIN/cc_head_p0" > "$RAW/nm_head_p0.txt"
    sha256sum "$BIN"/cc_*_p* "$BIN"/wf_base "$BIN"/wf_head > "$RAW/binaries.sha256"
}

step_obj_census() {
    rm -rf "$SHM" && mkdir -p "$SHM"/{base,head}/{lua,musl}
    printf 'corpus\tbase_text\thead_text\tdelta_bytes\tdelta_pct\tobj_equal\n' > "$RAW/obj_text_census.tsv"
    for c in sqlite3 shell raddbg radbin lnk; do
        setup_corpus "$c"
        (cd "$CORP_CWD" && "$BIN/cc_base_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM/base/${c}.o")
        (cd "$CORP_CWD" && "$BIN/cc_head_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM/head/${c}.o")
        bt=$(size "$SHM/base/${c}.o" | awk 'NR==2{print $1}')
        ht=$(size "$SHM/head/${c}.o" | awk 'NR==2{print $1}')
        eq=diff; cmp -s "$SHM/base/${c}.o" "$SHM/head/${c}.o" && eq=equal
        awk -v c="$c" -v b="$bt" -v h="$ht" -v eq="$eq" 'BEGIN{printf "%s\t%d\t%d\t%+d\t%+.4f%%\t%s\n", c, b, h, h-b, (h-b)*100.0/b, eq}' >> "$RAW/obj_text_census.tsv"
    done
    for c in lua musl; do
        setup_corpus "$c"
        (cd "$SHM/base/$c" && "$BIN/cc_base_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        (cd "$SHM/head/$c" && "$BIN/cc_head_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        bt=$(size "$SHM/base/$c"/*.o | awk 'NR>1{s+=$1} END{print s}')
        ht=$(size "$SHM/head/$c"/*.o | awk 'NR>1{s+=$1} END{print s}')
        eq_cnt=0; tot_cnt=0
        for o in "$SHM/base/$c"/*.o; do
            tot_cnt=$((tot_cnt+1))
            cmp -s "$o" "$SHM/head/$c/$(basename "$o")" && eq_cnt=$((eq_cnt+1))
        done
        label=$c; [ "$c" = lua ] && label=lua33; [ "$c" = musl ] && label=musl1336
        awk -v c="$label" -v b="$bt" -v h="$ht" -v e="$eq_cnt" -v t="$tot_cnt" 'BEGIN{printf "%s\t%d\t%d\t%+d\t%+.4f%%\t%d/%d_equal\n", c, b, h, h-b, (h-b)*100.0/b, e, t}' >> "$RAW/obj_text_census.tsv"
    done
    cat "$RAW/obj_text_census.tsv"
    rm -rf "$SHM"
}

step_pair_corpus() {
    local c="$1"
    setup_corpus "$c"
    rm -rf "$SHM" && mkdir -p "$SHM/lua" "$SHM/musl"
    : > "$RAW/pair_${c}.summary.txt"
    for p in 0 1040 2096; do
        echo "=== corpus=$c pad=$p ===" >> "$RAW/pair_${c}.summary.txt"
        if [ "$CORP_SINGLE" = "1" ]; then
            "$WF_BENCH" --cpu 2 --reps 15 --bytes "$CORP_BYTES" --pair --raw "$RAW/pair_${c}_p${p}.raw" -C "$CORP_CWD" -- \
                base "$BIN/cc_base_p$p" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM/${c}_base.o" ::: \
                head "$BIN/cc_head_p$p" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM/${c}_head.o" \
                >> "$RAW/pair_${c}.summary.txt"
        else
            "$WF_BENCH" --cpu 2 --reps 15 --bytes "$CORP_BYTES" --pair --raw "$RAW/pair_${c}_p${p}.raw" -C "$CORP_CWD" -- \
                base "$BIN/cc_base_p$p" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" ::: \
                head "$BIN/cc_head_p$p" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" \
                >> "$RAW/pair_${c}.summary.txt"
        fi
    done
    cat "$RAW/pair_${c}.summary.txt"
    rm -rf "$SHM"
}

step_perf_stages() {
    rm -rf "$SHM" && mkdir -p "$SHM"
    for c in raddbg radbin lnk sqlite3 shell; do
        setup_corpus "$c"
        (cd "$CORP_CWD" && taskset -c 2 "$BIN/wf_base" --perf-stages 5 "${CORP_FILES[0]}" "$SHM/${c}_base.o" "${STAGE_FLAGS[@]}") > "$RAW/stages_${c}_base.txt" 2>&1
        (cd "$CORP_CWD" && taskset -c 2 "$BIN/wf_head" --perf-stages 5 "${CORP_FILES[0]}" "$SHM/${c}_head.o" "${STAGE_FLAGS[@]}") > "$RAW/stages_${c}_head.txt" 2>&1
    done
    rm -rf "$SHM"
    for c in raddbg radbin lnk sqlite3 shell; do
        echo "=== stages $c ==="
        grep -E 'uninstrumented_ref|FUNC_BODY|SUM_STAGES|mops=' "$RAW/stages_${c}_base.txt"
        echo "--- head ---"
        grep -E 'uninstrumented_ref|FUNC_BODY|SUM_STAGES|mops=' "$RAW/stages_${c}_head.txt"
    done
}

step_perf_stat_raddbg() {
    setup_corpus raddbg
    rm -rf "$SHM" && mkdir -p "$SHM"
    (cd "$CORP_CWD" && taskset -c 2 perf stat -j -r 10 -e cycles:u,instructions:u,branches:u,branch-misses:u \
        "$BIN/cc_base_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM/raddbg_b.o") 2> "$RAW/perf_stat_raddbg_base.jsonl"
    (cd "$CORP_CWD" && taskset -c 2 perf stat -j -r 10 -e cycles:u,instructions:u,branches:u,branch-misses:u \
        "$BIN/cc_head_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM/raddbg_h.o") 2> "$RAW/perf_stat_raddbg_head.jsonl"
    echo "--- base perf stat ---"
    cat "$RAW/perf_stat_raddbg_base.jsonl"
    echo "--- head perf stat ---"
    cat "$RAW/perf_stat_raddbg_head.jsonl"
    rm -rf "$SHM"
}

step_perf_rec_raddbg() {
    setup_corpus raddbg
    rm -rf "$SHM" && mkdir -p "$SHM"
    for arm in base head; do
        cat > "$SHM/run_${arm}.sh" << SUBEOF
#!/usr/bin/env bash
set -euo pipefail
cd "$CORP_CWD"
for i in \$(seq 1 20); do
    "$BIN/cc_${arm}_p0" $(printf '%q ' "${CORP_FLAGS[@]}" "${CORP_FILES[@]}") -o "$SHM/r_${arm}.o"
done
SUBEOF
        chmod +x "$SHM/run_${arm}.sh"
        taskset -c 2 perf record -e cycles:u -c 100003 -o "$SHM/perf_${arm}.data" -- "$SHM/run_${arm}.sh" > "$RAW/perf_record_${arm}.log" 2>&1
        perf report -i "$SHM/perf_${arm}.data" --stdio --no-children --sort dso,symbol -n --percent-limit 0.05 > "$RAW/perf_report_raddbg_${arm}.txt" 2>&1
    done
    echo "=== TARGET SYMBOLS (base) ==="
    grep -E 'Event count|wf_infer_expr_type|wf_init_|wf_emit_packed_str' "$RAW/perf_report_raddbg_base.txt" || true
    echo "=== TARGET SYMBOLS (head) ==="
    grep -E 'Event count|wf_infer_expr_type|wf_init_|wf_emit_packed_str' "$RAW/perf_report_raddbg_head.txt" || true
    rm -rf "$SHM"
}

step_runtime_parity() {
    rm -rf "$SHM" && mkdir -p "$SHM"
    # 1. radbin --rdi runtime parity (radbin .text shrank -0.41%!)
    setup_corpus radbin
    for arm in base head; do
        (cd "$CORP_CWD" && "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM/radbin_${arm}.o")
        "$CLANG" -no-pie "$SHM/radbin_${arm}.o" -lm -lpthread -ldl -o "$SHM/radbin_${arm}"
    done
    "$SHM/radbin_base" --rdi "$BIN/wf_base" "--out:$SHM/out_base.rdi" --thread_count:1 >/dev/null
    "$SHM/radbin_head" --rdi "$BIN/wf_base" "--out:$SHM/out_head.rdi" --thread_count:1 >/dev/null
    cmp "$SHM/out_base.rdi" "$SHM/out_head.rdi"
    echo "RADBIN_RDI_BYTE_EQUAL"
    "$WF_BENCH" --cpu 2 --reps 9 --pair --raw "$RAW/runtime_radbin.raw" -- \
        base "$SHM/radbin_base" --rdi "$BIN/wf_base" "--out:$SHM/run_b.rdi" --thread_count:1 ::: \
        head "$SHM/radbin_head" --rdi "$BIN/wf_base" "--out:$SHM/run_h.rdi" --thread_count:1 \
        > "$RAW/runtime_radbin.summary.txt"
    cat "$RAW/runtime_radbin.summary.txt"

    # 2. sqlite3 speedtest1 runtime parity
    for arm in base head; do
        "$BIN/cc_${arm}_p0" -c -w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_ENABLE_RTREE "$CORP/sqlite/sqlite3.c" -o "$SHM/sqlite3_${arm}.o"
        "$BIN/cc_${arm}_p0" -c -w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_ENABLE_RTREE "$SPEEDTEST_C" -o "$SHM/speedtest1_${arm}.o"
        "$CLANG" -no-pie "$SHM/sqlite3_${arm}.o" "$SHM/speedtest1_${arm}.o" -lm -lpthread -ldl -o "$SHM/speedtest1_${arm}"
    done
    "$WF_BENCH" --cpu 2 --reps 9 --pair --raw "$RAW/runtime_speedtest1.raw" -- \
        base "$SHM/speedtest1_base" --size 5 --memdb ::: \
        head "$SHM/speedtest1_head" --size 5 --memdb \
        > "$RAW/runtime_speedtest1.summary.txt"
    cat "$RAW/runtime_speedtest1.summary.txt"
    rm -rf "$SHM"
}

if [ "${1:-}" = "--step" ]; then
    shift
    "$@"
    exit 0
fi

SELF="$(realpath "$0")"

echo "=== A. ALL 9/9 WF_GATES ON FINAL CODE ==="
for g in build self tile ctest sqlite lua musl rad san; do
    run_locked "gate_$g" "wf #5275 final gate: $g" 180 "$SELF" --step step_gate "$g"
done
run_locked "extra_checks" "wf #5275 EvEmpty refusal & ld.lld parity" 60 "$SELF" --step step_extra_checks
for g in ctest sqlite lua rad; do
    run_locked "gate_${g}_clang" "wf #5275 clang-linker gate: $g" 120 "$SELF" --step step_gate "$g" clang
done

echo "=== B. BUILD HEAD 3 PLACEMENTS + STAGE DRIVER ==="
run_locked build_head "wf #5275 build final head 3 placements" 120 "$SELF" --step step_build_head

echo "=== C. OBJECT .text SIZE & PARITY CENSUS ==="
run_locked obj_census "wf #5275 final object .text census" 90 "$SELF" --step step_obj_census

echo "=== D. 3-PLACEMENT PAIRED COLD A/B (7 CORPORA x 3 PLACEMENTS x 15 ROUNDS) ==="
for c in raddbg sqlite3 lnk radbin shell lua musl; do
    echo "--- paired A/B: $c ---"
    run_locked "pair_$c" "wf #5275 final 3-placement paired A/B: $c" 180 "$SELF" --step step_pair_corpus "$c"
done

echo "=== E. --perf-stages 5 (5 SINGLE-TU CORPORA) ==="
run_locked perf_stages "wf #5275 final --perf-stages 5" 120 "$SELF" --step step_perf_stages

echo "=== F. COLD 4-PMC PERF STAT ON RADDBG (100.00% RUNNING SHARE) ==="
run_locked perf_stat_raddbg "wf #5275 final 4-PMC perf stat raddbg" 90 "$SELF" --step step_perf_stat_raddbg

echo "=== G. PERF RECORD CYCLES:U SYMBOL PROFILE ON RADDBG (20x LOOP) ==="
run_locked perf_rec_raddbg "wf #5275 final perf record cycles:u raddbg" 90 "$SELF" --step step_perf_rec_raddbg

echo "=== H. RUNTIME PARITY (<= 2% GATE) ON RADBIN & SQLITE3 SPEEDTEST1 ==="
run_locked runtime_parity "wf #5275 runtime parity radbin & speedtest1" 120 "$SELF" --step step_runtime_parity

echo "=== ALL_FINAL_5275_DONE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
