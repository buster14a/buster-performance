#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
source "$WORK/scripts/corpora.sh"

mkdir -p "$RAW/part_b" "$RAW/locks"

OUT="/dev/shm/wf_5248_part_b_$$"
rm -rf "$OUT"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT

# 5 strictly non-multiplexed passes (<= 4 HW PMCs each -> 100.00% running share!)
PASS_NAMES=(core tlb_l1i topdown_oc itlb_l2 itlb_pgsz)
PASS_EVENTS=(
    "cycles:u,cycles:k,instructions:u,branches:u,minor-faults,major-faults"
    "branch-misses:u,iTLB-load-misses:u,dTLB-load-misses:u,L1-icache-load-misses:u"
    "de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,op_cache_hit_miss.op_cache_miss:u,op_cache_hit_miss.all_op_cache_accesses:u"
    "bp_l1_tlb_miss_l2_tlb_hit:u,bp_l1_tlb_miss_l2_tlb_miss.all:u,ic_cache_fill_l2:u,ex_ret_ops:u"
    "bp_l1_tlb_fetch_hit.if4k:u,bp_l1_tlb_fetch_hit.if2m:u,ic_tag_hit_miss.instruction_cache_miss:u,ic_tag_hit_miss.all_instruction_cache_accesses:u"
)

for c in "${ALL_CORPORA[@]}"; do
    case "$c" in
        stdio_med) reps=100 ;;
        shell)     reps=25 ;;
        sqlite)    reps=15 ;;
        lua)       reps=15 ;;
        radbin)    reps=15 ;;
        lnk)       reps=15 ;;
        musl)      reps=11 ;;
        raddbg)    reps=11 ;;
    esac

    run_locked "Part B stock PMU 5 passes ($c x$reps)" "$RAW/locks/part_b_pmu_${c}.log" bash -c '
        set -euo pipefail
        source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
        source "$WORK/scripts/corpora.sh"
        c="$1"; reps="$2"; OUT="$3"
        d="$OUT/$c"
        corpus_setup "$c" "$d"

        PASS_NAMES=(core tlb_l1i topdown_oc itlb_l2 itlb_pgsz)
        PASS_EVENTS=(
            "cycles:u,cycles:k,instructions:u,branches:u,minor-faults,major-faults"
            "branch-misses:u,iTLB-load-misses:u,dTLB-load-misses:u,L1-icache-load-misses:u"
            "de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,op_cache_hit_miss.op_cache_miss:u,op_cache_hit_miss.all_op_cache_accesses:u"
            "bp_l1_tlb_miss_l2_tlb_hit:u,bp_l1_tlb_miss_l2_tlb_miss.all:u,ic_cache_fill_l2:u,ex_ret_ops:u"
            "bp_l1_tlb_fetch_hit.if4k:u,bp_l1_tlb_fetch_hit.if2m:u,ic_tag_hit_miss.instruction_cache_miss:u,ic_tag_hit_miss.all_instruction_cache_accesses:u"
        )

        # Warmup
        (cd "$d" && taskset -c 2 "$BIN/buster-wf-cc" "${C_ARGS[@]}")

        for idx in 0 1 2 3 4; do
            pname="${PASS_NAMES[$idx]}"
            pevs="${PASS_EVENTS[$idx]}"
            jout="$RAW/part_b/pmu_${c}_${pname}.json"
            (cd "$d" && taskset -c 2 perf stat -j -r "$reps" -e "$pevs" -o "$jout" -- "$BIN/buster-wf-cc" "${C_ARGS[@]}")
        done
        echo "DONE PMU $c"
    ' _ "$c" "$reps" "$OUT"
done

# Also collect buster-wf --perf-stages 5 on single-TU corpora (sqlite, shell, radbin, lnk, raddbg, stdio_med)
for c in stdio_med shell sqlite radbin lnk raddbg; do
    run_locked "Part B --perf-stages ($c)" "$RAW/locks/part_b_stages_${c}.log" bash -c '
        set -euo pipefail
        source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
        source "$WORK/scripts/corpora.sh"
        c="$1"; OUT="$2"
        d="$OUT/stages_$c"
        mkdir -p "$d"
        case "$c" in
            stdio_med)
                taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$HELLO_C" "$d/o.o" > "$RAW/part_b/stages_${c}.txt" 2>&1 ;;
            sqlite)
                taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$CORP/sqlite/sqlite3.c" "$d/o.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION > "$RAW/part_b/stages_${c}.txt" 2>&1 ;;
            shell)
                taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$CORP/sqlite/shell.c" "$d/o.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" > "$RAW/part_b/stages_${c}.txt" 2>&1 ;;
            radbin)
                taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$RAD/src/radbin/radbin_main.c" "$d/o.o" \
                    -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 \
                    '\''-DBUILD_GIT_HASH="5b0d5f6"'\'' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
                    -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" \
                    -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system" > "$RAW/part_b/stages_${c}.txt" 2>&1 ;;
            lnk)
                taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$RAD/src/linker/lnk.c" "$d/o.o" \
                    -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 \
                    '\''-DBUILD_GIT_HASH="5b0d5f6"'\'' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
                    -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" \
                    -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system" > "$RAW/part_b/stages_${c}.txt" 2>&1 ;;
            raddbg)
                taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$RAD/src/raddbg/raddbg_main.c" "$d/o.o" \
                    -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 \
                    '\''-DBUILD_GIT_HASH="5b0d5f6"'\'' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
                    -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" \
                    -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system" > "$RAW/part_b/stages_${c}.txt" 2>&1 ;;
        esac
        echo "DONE stages $c"
    ' _ "$c" "$OUT"
done
echo "=== PART B COMPLETE ==="
