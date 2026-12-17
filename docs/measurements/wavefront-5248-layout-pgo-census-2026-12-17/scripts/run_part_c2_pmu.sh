#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
source "$WORK/scripts/corpora.sh"

mkdir -p "$RAW/part_c/pmu" "$RAW/locks"

OUT="/dev/shm/wf_5248_part_c2_$$"
rm -rf "$OUT"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT

for v in pgo_p0 pgosplit_p0 pgo_huge_4k pgo_huge_2m; do
    case "$v" in
        pgo_p0)      vbin="$BIN/buster-wf-cc-pgo-p0" ;;
        pgosplit_p0) vbin="$BIN/buster-wf-cc-pgosplit-p0" ;;
        pgo_huge_4k) vbin="$BIN/buster-wf-cc-pgo-huge-4k" ;;
        pgo_huge_2m) vbin="$BIN/buster-wf-cc-pgo-huge-2m" ;;
    esac
    for c in "${ALL_CORPORA[@]}"; do
        case "$c" in
            stdio_med) reps=100 ;;
            shell)     reps=21 ;;
            sqlite)    reps=13 ;;
            lua)       reps=13 ;;
            radbin)    reps=13 ;;
            lnk)       reps=11 ;;
            musl)      reps=9 ;;
            raddbg)    reps=9 ;;
        esac
        run_locked "Part C PMU $v ($c x$reps)" "$RAW/locks/part_c_pmu_${v}_${c}.log" bash -c '
            set -euo pipefail
            source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
            source "$WORK/scripts/corpora.sh"
            v="$1"; vbin="$2"; c="$3"; reps="$4"; OUT="$5"
            d="$OUT/pmu_${v}_${c}"
            rm -rf "$d"
            corpus_setup "$c" "$d"
            PASS_NAMES=(core tlb_l1i topdown_oc itlb_pgsz)
            PASS_EVENTS=(
                "cycles:u,cycles:k,instructions:u,branches:u,minor-faults"
                "branch-misses:u,iTLB-load-misses:u,dTLB-load-misses:u,L1-icache-load-misses:u"
                "de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,op_cache_hit_miss.op_cache_miss:u,op_cache_hit_miss.all_op_cache_accesses:u"
                "bp_l1_tlb_miss_l2_tlb_hit:u,bp_l1_tlb_miss_l2_tlb_miss.all:u,bp_l1_tlb_fetch_hit.if4k:u,bp_l1_tlb_fetch_hit.if2m:u"
            )
            (cd "$d" && taskset -c 2 "$vbin" "${C_ARGS[@]}")
            for idx in 0 1 2 3; do
                pname="${PASS_NAMES[$idx]}"
                pevs="${PASS_EVENTS[$idx]}"
                (cd "$d" && taskset -c 2 perf stat -j -r "$reps" -e "$pevs" -o "$RAW/part_c/pmu/${v}_${c}_${pname}.json" -- "$vbin" "${C_ARGS[@]}")
            done
            rm -rf "$d"
            echo "DONE PMU $v $c"
        ' _ "$v" "$vbin" "$c" "$reps" "$OUT"
    done
done
echo "=== PART C2 PMU COMPLETE ==="
