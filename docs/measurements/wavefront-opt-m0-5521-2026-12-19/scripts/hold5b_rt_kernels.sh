#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5521-m0-agy"
BIN="$DIR/bin"
OUT="$DIR/out/rt_baselines"
RTB="$DIR/rt_bins"
OB="$DIR/repo/tests/wavefront/opt_bench"
CI_CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
mkdir -p "$OUT" "$RTB/al" "$RTB/t2" /dev/shm/wf_m02_k

echo "=== PRE-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8

CFGS=(
    "wf_o0:1:-O0:none"
    "clang_o0_x64:0:-O0:x86-64"
    "clang_o2_x64:0:-O2:x86-64"
    "clang_o3_x64:0:-O3:x86-64"
    "clang_o0_z5:0:-O0:znver5"
    "clang_o2_z5:0:-O2:znver5"
    "clang_o3_z5:0:-O3:znver5"
)

echo "=== BUILD & VERIFY ARRAY_LOOPS (28 kernels, 7 configs x 3 placements, default FMA on znver5) ==="
"$CI_CLANG" -O2 -march=znver5 -Wall -Wextra -Werror "-I$OB" -c "$OB/array_loops_harness.c" -o /dev/shm/wf_m02_k/al_h.o
for entry in "${CFGS[@]}"; do
    IFS=: read -r tag is_wf opt march <<< "$entry"
    ko="/dev/shm/wf_m02_k/al_k_${tag}.o"
    if [ "$is_wf" = "1" ]; then
        "$BIN/buster-wf-cc" -c "-I$OB" "$OB/array_loops.c" -o "$ko"
    else
        "$CI_CLANG" "$opt" "-march=$march" -Wall -Wextra -Werror "-I$OB" -c "$OB/array_loops.c" -o "$ko"
    fi
    for p in 0 1040 2096; do
        exe="$RTB/al/al_${tag}_p${p}"
        "$CI_CLANG" -no-pie "$RTB/pad/pad_${p}.o" /dev/shm/wf_m02_k/al_h.o "$ko" -o "$exe" -lm
    done
    "$RTB/al/al_${tag}_p0" check > "/dev/shm/wf_m02_k/al_${tag}.chk"
    if [ "$tag" != "wf_o0" ]; then
        if [ "$march" = "x86-64" ]; then
            cmp -s /dev/shm/wf_m02_k/al_wf_o0.chk "/dev/shm/wf_m02_k/al_${tag}.chk"
        else
            # znver5 contracts a*b+c to FMA by default at -O0/-O2/-O3; check 23/23 non-FMA bit-equal to wf_o0
            # AND 28/28 bit-equal across clang_o0_z5 / clang_o2_z5 / clang_o3_z5!
            grep -vE '^(saxpy_f32|daxpy_f64|dot_f32|dot_f64|matmul_f32) ' /dev/shm/wf_m02_k/al_wf_o0.chk > /dev/shm/wf_m02_k/ref_nofma.chk
            grep -vE '^(saxpy_f32|daxpy_f64|dot_f32|dot_f64|matmul_f32) ' "/dev/shm/wf_m02_k/al_${tag}.chk" > /dev/shm/wf_m02_k/cur_nofma.chk
            cmp -s /dev/shm/wf_m02_k/ref_nofma.chk /dev/shm/wf_m02_k/cur_nofma.chk
            if [ "$tag" != "clang_o0_z5" ]; then
                cmp -s /dev/shm/wf_m02_k/al_clang_o0_z5.chk "/dev/shm/wf_m02_k/al_${tag}.chk"
            fi
        fi
    fi
done
echo "array_loops verification: PASS (28/28 bit-equal across x86-64 & wf_o0; 28/28 bit-equal across znver5 FMA configs; 23/23 non-FMA bit-equal across all 7)"

echo "=== BENCHMARK ARRAY_LOOPS (CPU 2, 3 placements x 3 trials, auto-calibrated >=25ms/kernel) ==="
{
    printf "config\tplacement\ttrial\tkernel\tgroup\telements\treps\tseconds\tns_per_elem\tdigest\n"
    for entry in "${CFGS[@]}"; do
        IFS=: read -r tag _ _ _ <<< "$entry"
        for p in 0 1040 2096; do
            exe="$RTB/al/al_${tag}_p${p}"
            for tr in 1 2 3; do
                taskset -c 2 "$exe" bench all 0 | awk -v c="$tag" -v p="p$p" -v t="$tr" '{printf "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n", c, p, t, $1, $2, $3, $4, $5, $6, $7}'
            done
        done
    done
} > "$OUT/array_loops_times.tsv"
echo "array_loops rows: $(wc -l < "$OUT/array_loops_times.tsv")"

echo "=== BUILD & VERIFY TRACK-2 (T1-T5, 7 configs x 3 placements + AVX-512 hand ceilings) ==="
"$CI_CLANG" -O3 -march=znver5 -Wall -Wextra -Werror "-I$OB" -c "$OB/track2_hand.c" -o /dev/shm/wf_m02_k/t2_hand.o
"$CI_CLANG" -O3 -march=znver5 -ffp-contract=off -DBUSTER_T2_NOFMA=1 -Wall -Wextra -Werror "-I$OB" -c "$OB/track2_hand.c" -o /dev/shm/wf_m02_k/t2_hand_nf.o
"$CI_CLANG" -O2 -march=znver5 -DBUSTER_T2_HAVE_C17_STATIC=1 -Wall -Wextra -Werror "-I$OB" -c "$OB/track2_harness.c" -o /dev/shm/wf_m02_k/t2_h_c17.o
"$CI_CLANG" -O2 -march=znver5 -DBUSTER_T2_HAVE_C17_STATIC=0 -Wall -Wextra -Werror "-I$OB" -c "$OB/track2_harness.c" -o /dev/shm/wf_m02_k/t2_h_noc17.o

for entry in "${CFGS[@]}"; do
    IFS=: read -r tag is_wf opt march <<< "$entry"
    po="/dev/shm/wf_m02_k/t2_p_${tag}.o"
    pnfo="/dev/shm/wf_m02_k/t2_pnf_${tag}.o"
    lo="/dev/shm/wf_m02_k/t2_l_${tag}.o"
    c17o="/dev/shm/wf_m02_k/t2_c17_${tag}.o"
    if [ "$is_wf" = "1" ]; then
        "$BIN/buster-wf-cc" -c "-I$OB" "$OB/track2_plain.c" -o "$po"
        "$BIN/buster-wf-cc" -c -DBUSTER_T2_NOFMA=1 "-I$OB" "$OB/track2_plain.c" -o "$pnfo"
        "$BIN/buster-wf-cc" -c "-I$OB" "$OB/track2_legality.c" -o "$lo"
        for p in 0 1040 2096; do
            "$CI_CLANG" -no-pie "$RTB/pad/pad_${p}.o" /dev/shm/wf_m02_k/t2_h_noc17.o "$po" "$pnfo" "$lo" \
                /dev/shm/wf_m02_k/t2_hand.o /dev/shm/wf_m02_k/t2_hand_nf.o -o "$RTB/t2/t2_${tag}_p${p}" -lm
        done
    else
        "$CI_CLANG" "$opt" "-march=$march" -Wall -Wextra -Werror "-I$OB" -c "$OB/track2_plain.c" -o "$po"
        "$CI_CLANG" "$opt" "-march=$march" -ffp-contract=off -DBUSTER_T2_NOFMA=1 -Wall -Wextra -Werror "-I$OB" -c "$OB/track2_plain.c" -o "$pnfo"
        "$CI_CLANG" "$opt" "-march=$march" -Wall -Wextra -Werror "-I$OB" -c "$OB/track2_legality.c" -o "$lo"
        "$CI_CLANG" "$opt" "-march=$march" -Wall -Wextra -Werror "-I$OB" -c "$OB/track2_c17_static.c" -o "$c17o"
        for p in 0 1040 2096; do
            "$CI_CLANG" -no-pie "$RTB/pad/pad_${p}.o" /dev/shm/wf_m02_k/t2_h_c17.o "$po" "$pnfo" "$lo" "$c17o" \
                /dev/shm/wf_m02_k/t2_hand.o /dev/shm/wf_m02_k/t2_hand_nf.o -o "$RTB/t2/t2_${tag}_p${p}" -lm
        done
    fi
    "$RTB/t2/t2_${tag}_p0" check
done

echo "=== BENCHMARK TRACK-2 DUT (CPU 2, 14 cases x 7 configs x 3 placements x 3 trials) ==="
{
    printf "config\tplacement\ttrial\tcase\ttrack\tmode\treps\tseconds\tdigest\n"
    for entry in "${CFGS[@]}"; do
        IFS=: read -r tag _ _ _ <<< "$entry"
        for p in 0 1040 2096; do
            exe="$RTB/t2/t2_${tag}_p${p}"
            for tr in 1 2 3; do
                taskset -c 2 "$exe" bench all 0 | awk -v c="$tag" -v p="p$p" -v t="$tr" '{printf "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n", c, p, t, $1, $2, $3, $4, $5, $6}'
            done
        done
    done
    HAND_CASES=(
        "t1_matmul_f32_480:20"
        "t1_matmul_f64_480:10"
        "t1_matvec_f32_480:2000"
        "t1_fir_f32_taps64:4000"
        "t2_compact_u8_50:2000"
        "t2_compact_u32_50:2000"
        "t2_compact_u64_50:2000"
        "t3_find_u8_1023:400000"
        "t3_find_u8_4095:100000"
        "t4_lut16_4096:40000"
        "t4_lut64_4096:40000"
        "t4_lut256_4096:40000"
        "t5_crc_const_4096:40000"
        "t5_crc_runtime_4096:40000"
    )
    for p in 0 1040 2096; do
        exe="$RTB/t2/t2_clang_o3_z5_p${p}"
        for tr in 1 2 3 4 5; do
            for hc in "${HAND_CASES[@]}"; do
                IFS=: read -r cname hreps <<< "$hc"
                taskset -c 2 "$exe" bench-hand "$cname" "$hreps" | awk -v p="p$p" -v t="$tr" '{printf "hand_avx512\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n", p, t, $1, $2, $3, $4, $5, $6}'
            done
        done
    done
} > "$OUT/track2_times.tsv"
echo "track2 rows: $(wc -l < "$OUT/track2_times.tsv")"

rm -rf /dev/shm/wf_m02_k
echo "=== POST-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
