#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5521-m0-agy"
BIN="$DIR/bin"
OUT="$DIR/out/aa_runtime"
RTB="$DIR/rt_bins"
mkdir -p "$OUT" /dev/shm/wf_aa_rtk

echo "=== PRE-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8

# 1. Refine sub-10ms hand_avx512 ceilings to >=15ms measurement duration (3 placements x 5 trials)
echo "=== REFINING FAST HAND_AVX512 CEILINGS (>=15ms/run) ==="
{
    printf "config\tplacement\ttrial\tcase\ttrack\tmode\treps\tseconds\tdigest\n"
    FAST_HAND=(
        "t2_compact_u8_50:40000"
        "t2_compact_u32_50:10000"
        "t3_find_u8_1023:5000000"
        "t3_find_u8_4095:1500000"
        "t4_lut16_4096:1500000"
        "t4_lut64_4096:1500000"
        "t4_lut256_4096:1000000"
        "t5_crc_const_4096:400000"
        "t5_crc_runtime_4096:400000"
    )
    for p in 0 1040 2096; do
        exe="$RTB/t2/t2_clang_o3_z5_p${p}"
        for tr in 1 2 3 4 5; do
            for hc in "${FAST_HAND[@]}"; do
                IFS=: read -r cname hreps <<< "$hc"
                taskset -c 2 "$exe" bench-hand "$cname" "$hreps" | awk -v p="p$p" -v t="$tr" '{printf "hand_avx512\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n", p, t, $1, $2, $3, $4, $5, $6}'
            done
        done
    done
} > "$DIR/out/rt_baselines/track2_hand_refined.tsv"
echo "refined hand rows: $(wc -l < "$DIR/out/rt_baselines/track2_hand_refined.tsv")"

# 2. array_loops same-binary A/A (8 representative kernels x 3 placements x 25 pairs = 75 pairs/kernel)
# Calibrate fixed rep counts once on p0 so each run is ~20-25ms
AL_KERNELS=(sum_i32 dot_i16 saxpy_f32 blend_u8 rgb_to_gray matmul_f32 dot_f64 crc32_table)
declare -A AL_REPS
for k in "${AL_KERNELS[@]}"; do
    r=$(taskset -c 2 "$RTB/al/al_clang_o2_z5_p0" bench "$k" 0 | awk '{print $4}')
    AL_REPS[$k]="$r"
    echo "calibrated al $k reps=$r"
done

{
    for p in 0 1040 2096; do
        cp "$RTB/al/al_clang_o2_z5_p${p}" "/dev/shm/wf_aa_rtk/al_p${p}_A"
        cp "$RTB/al/al_clang_o2_z5_p${p}" "/dev/shm/wf_aa_rtk/al_p${p}_B"
        for k in "${AL_KERNELS[@]}"; do
            echo ">>> AA array_loops clang_o2_z5 p${p} ${k} reps=${AL_REPS[$k]}"
            "$BIN/wf_opt_bench" --pair-run --cpu 2 --reps 25 \
                --label-a "A" --label-b "B" \
                --raw "$OUT/al_p${p}_${k}.tsv" -- \
                "/dev/shm/wf_aa_rtk/al_p${p}_A" bench "$k" "${AL_REPS[$k]}" \
                ::: \
                "/dev/shm/wf_aa_rtk/al_p${p}_B" bench "$k" "${AL_REPS[$k]}"
        done
    done

    # 3. Track-2 same-binary A/A (6 primary T1-T5 cases + 2 hand_avx512 cases x 3 placements x 25 pairs)
    T2_AA=(
        "t1_matmul_f32_480:bench:1"
        "t1_fir_f32_taps64:bench:400"
        "t2_compact_u32_50:bench:200"
        "t3_find_u8_4095:bench:30000"
        "t4_lut256_4096:bench:40000"
        "t5_crc_const_4096:bench:4000"
        "t1_matmul_f32_480:bench-hand:30"
        "t2_compact_u32_50:bench-hand:10000"
    )
    for p in 0 1040 2096; do
        cp "$RTB/t2/t2_clang_o2_z5_p${p}" "/dev/shm/wf_aa_rtk/t2_p${p}_A"
        cp "$RTB/t2/t2_clang_o2_z5_p${p}" "/dev/shm/wf_aa_rtk/t2_p${p}_B"
        for tc in "${T2_AA[@]}"; do
            IFS=: read -r cname mode creps <<< "$tc"
            tag="${cname}_${mode}"
            echo ">>> AA track2 clang_o2_z5 p${p} ${tag} reps=${creps}"
            "$BIN/wf_opt_bench" --pair-run --cpu 2 --reps 25 \
                --label-a "A" --label-b "B" \
                --raw "$OUT/t2_p${p}_${tag}.tsv" -- \
                "/dev/shm/wf_aa_rtk/t2_p${p}_A" "$mode" "$cname" "$creps" \
                ::: \
                "/dev/shm/wf_aa_rtk/t2_p${p}_B" "$mode" "$cname" "$creps"
        done
    done
} | tee "$OUT/part2_kernels.txt"

rm -rf /dev/shm/wf_aa_rtk
echo "=== POST-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
