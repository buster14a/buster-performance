#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh

mkdir -p "$OUT/part2/replay"

# Measure each placement (p0, p1040, p2096) in its own short exclusive.sh hold (~20-35s each)
# Uses 3 separate 4-PMC perf stat -j passes (100.00% running share) + --reps 0 load/warmup subtraction!
for pad in 0 1040 2096; do
    for corpus in sqlite3 raddbg; do
        reps=500
        if [ "$corpus" = "raddbg" ]; then reps=200; fi
        run_locked "p2_replay_${corpus}_p${pad}" bash -euo pipefail -c '
            source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh
            pad="$1"; corpus="$2"; reps="$3"
            bin="$BIN/replay/wf_v4c_replay_p${pad}"
            tr="$OUT/part2/traces/${corpus}.wfmtrace"
            odir="$OUT/part2/replay"

            for arm in stock stock_unpacked direct_opt direct_branchless direct_notrim direct_fixed_floor direct_call; do
                # Measure load+warmup baseline (reps=0) and reps+warmup (reps=$reps) across 3 x 4-PMC passes!
                for rtag in "base:0" "run:${reps}"; do
                    IFS=: read -r lbl rc <<< "$rtag"
                    taskset -c 2 perf stat -j -o "$odir/${corpus}_p${pad}_${arm}_${lbl}_p1.json" \
                        -e cycles:u,instructions:u,branches:u,branch-misses:u \
                        -- "$bin" --trace "$tr" --arm "$arm" --reps "$rc" > "$odir/${corpus}_p${pad}_${arm}_${lbl}_p1.out"
                    taskset -c 2 perf stat -j -o "$odir/${corpus}_p${pad}_${arm}_${lbl}_p2.json" \
                        -e L1-dcache-loads:u,L1-dcache-load-misses:u,l2_request_g1.rd_blk_x:u,l2_cache_req_stat.ls_rd_blk_c:u \
                        -- "$bin" --trace "$tr" --arm "$arm" --reps "$rc" > /dev/null
                    taskset -c 2 perf stat -j -o "$odir/${corpus}_p${pad}_${arm}_${lbl}_p3.json" \
                        -e L1-icache-load-misses:u,op_cache_hit_miss.op_cache_miss:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u \
                        -- "$bin" --trace "$tr" --arm "$arm" --reps "$rc" > /dev/null
                done
            done
        ' _ "$pad" "$corpus" "$reps"
    done
done

echo "PART2_REPLAY_COMPLETE"
