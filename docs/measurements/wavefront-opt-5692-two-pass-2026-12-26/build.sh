set -euo pipefail
out=$PWD
arm=$1
cd "$arm"
clang -std=c17 -O3 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc -Itools/wavefront -c tools/wavefront/wf_opt_b2_test.c -o "$out/$arm.o"
for pad in 0 512 1024; do
    clang -std=c17 -O3 -DWF_PAD_BYTES=$pad -c tools/wavefront/wf_pad.c -o "$out/pad$pad.o"
    clang -fuse-ld=lld -no-pie "$out/pad$pad.o" "$out/$arm.o" -lm -o "$out/$arm-$pad"
    nm -S --size-sort "$out/$arm-$pad" | grep -E 'wf_b2_soa_(live|dce)|wf_b2_(sweep_loops|compute_exact_loop_depth|place_swept_loops|nest_loop|loop_behind|compute_rpo)' > "$out/log/$arm-$pad.symbols"
    grep -E 'live_zmm_strips|live_dce$' "$out/log/$arm-$pad.symbols"
done
cp "$out/$arm-0" "$out/$arm-copy"
sha256sum "$out"/"$arm"-*
