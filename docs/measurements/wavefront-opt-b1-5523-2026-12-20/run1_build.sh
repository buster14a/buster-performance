#!/usr/bin/env bash
set -euo pipefail
W="$HOME/buster-fast-bench/5523-antigravity"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
mkdir -p "$W/bin" "$W/meta" "$W/logs"

{
    echo "=== BEFORE ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} > "$W/logs/run1_env.log"

{
    "$CLANG" --version | head -n 2
    uname -a
    lscpu | grep -E "Model name|CPU\(s\)|L1|L2|L3" || true
    cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null | sed 's/^/governor=/' || true
    echo "base_sha=42f304a6c1bfcfb4858c062e4cd210487e5bea93"
    echo "head_sha=e6f59eb79e1f2552e19441e7f39fae193fedbe57"
} > "$W/meta/env.txt"

# Build wf_bench
"$CLANG" -O2 -Wall -Wextra -Werror "$W/head/tools/wavefront/wf_bench.c" -o "$W/bin/wf_bench" -lm

# Build pad objects (0, 512, 1024 B) shifting .text and all hot named sections
for pad in 0 512 1024; do
    cat > "$W/bin/pad_b1_${pad}.s" <<ASM
.section .text,"ax",@progbits
.globl wf_pad_text_${pad}
wf_pad_text_${pad}:
.space ${pad}, 0xcc
.section .text.wf_hot_fe,"ax",@progbits
.space ${pad}, 0xcc
.section .text.wf_warm_fe,"ax",@progbits
.space ${pad}, 0xcc
.section .text.wf_hot_be,"ax",@progbits
.space ${pad}, 0xcc
.section .text.wf_warm_be,"ax",@progbits
.space ${pad}, 0xcc
.section .text.wf_hot_enc,"ax",@progbits
.space ${pad}, 0xcc
.section .text.wf_opt_b1,"ax",@progbits
.space ${pad}, 0xcc
.section .text.wf_opt_ssa,"ax",@progbits
.space ${pad}, 0xcc
ASM
    "$CLANG" -c "$W/bin/pad_b1_${pad}.s" -o "$W/bin/pad_b1_${pad}.o"
    "$CLANG" -O2 -c -DWF_PAD_BYTES="$pad" "$W/base/tools/wavefront/wf_pad.c" -o "$W/bin/pad_cc_${pad}.o"
done

# 1. -O0 buster-wf-cc bit-identity proof (base vs head)
for arm in base head; do
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -c -I"$W/$arm/src" \
        "$W/$arm/tools/wavefront/wf_cc.c" -o "$W/bin/${arm}_wf_cc.o"
    readelf -SW "$W/bin/${arm}_wf_cc.o" > "$W/meta/readelf_wf_cc_${arm}.txt"
    nm -u "$W/bin/${arm}_wf_cc.o" | sort > "$W/meta/nmu_wf_cc_${arm}.txt"
done
for pad in 0 512 1024; do
    "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
        "$W/bin/pad_cc_${pad}.o" "$W/bin/head_wf_cc.o" -o "$W/bin/wf_cc_p${pad}"
done

sha256sum "$W/bin/base_wf_cc.o" "$W/bin/head_wf_cc.o" | tee "$W/meta/wf_cc_sha256.txt"
diff -u "$W/meta/nmu_wf_cc_base.txt" "$W/meta/nmu_wf_cc_head.txt" > "$W/meta/nmu_wf_cc_diff.txt" || true

# 2. M1a wf_opt_ir_test (12/12 + #5549 complexity guard)
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -I"$W/head/src" \
    "$W/head/tools/wavefront/wf_opt_ir_test.c" -o "$W/bin/wf_opt_ir_test" -lm
taskset -c 2 "$W/bin/wf_opt_ir_test" | tee "$W/logs/wf_opt_ir_test.log"

# 3. B1 Arm 1 (Direct) and Arm 2 (c_wavefront_lower.c sink) in Release -march=znver5 (3 placements)
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -g -DBUSTER_WF_B1_ARM=1 -c -I"$W/head/src" \
    "$W/head/tools/wavefront/wf_opt_b1_test.c" -o "$W/bin/arm1_b1.o"
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -g -DBUSTER_WF_B1_ARM=2 -c -I"$W/head/src" \
    "$W/head/tools/wavefront/wf_opt_b1_test.c" -o "$W/bin/arm2_b1.o"

for arm in arm1 arm2; do
    readelf -SW "$W/bin/${arm}_b1.o" > "$W/meta/readelf_${arm}.txt"
    for pad in 0 512 1024; do
        "$CLANG" "$W/bin/pad_b1_${pad}.o" "$W/bin/${arm}_b1.o" -o "$W/bin/${arm}_p${pad}" -lm
    done
done

python3 - "$W/meta/readelf_wf_cc_base.txt" "$W/meta/readelf_wf_cc_head.txt" "$W/meta/readelf_arm1.txt" "$W/meta/readelf_arm2.txt" <<'PY' | tee "$W/meta/sections_summary.txt"
import sys, re
def parse(p):
    d = {}
    for l in open(p):
        m = re.search(r'(\.text\S*)\s+PROGBITS\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)', l)
        if m: d[m.group(1)] = int(m.group(2), 16)
    return d
b, h, a1, a2 = [parse(p) for p in sys.argv[1:5]]
print("=== -O0 wf_cc.o section delta (base vs head) ===")
for k in sorted(set(b) | set(h)):
    bv, hv = b.get(k, 0), h.get(k, 0)
    print(f"  {k:24s}: base={bv:7d} head={hv:7d} delta={hv-bv:+7d}")
print("\n=== B1 Arm 1 vs Arm 2 .text* sections ===")
for k in sorted(set(a1) | set(a2)):
    v1, v2 = a1.get(k, 0), a2.get(k, 0)
    print(f"  {k:24s}: arm1={v1:7d} ({v1/1024:5.1f} KiB)  arm2={v2:7d} ({v2/1024:5.1f} KiB)  diff={v2-v1:+7d}")
PY

{
    echo "=== AFTER ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} >> "$W/logs/run1_env.log"
echo "RUN1_BUILD_OK"
