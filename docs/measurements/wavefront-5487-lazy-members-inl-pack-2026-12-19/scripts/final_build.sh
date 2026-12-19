#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/5487-agy/scripts/common.sh"

{
    echo "=== HOST PROVENANCE ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    uname -a
    "$CLANG" --version | head -n 2
    echo "cpu2_gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor)"
    echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online)"
    echo "loadavg=$(cat /proc/loadavg)"
} | tee "$W/logs/host_provenance.txt"

for arm in base head; do
    R="$W/$arm"
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
        -I"$R/src" -c "$R/tools/wavefront/wf_cc.c" -o "$W/bin/final_${arm}_wf_cc.o" &
    "$CLANG" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
        -I"$R/src" "$R/tools/wavefront/wf_driver.c" -o "$W/bin/final_${arm}_buster-wf" -lm &
done
wait

for arm in base head; do
    R="$W/$arm"
    for pad in 0 1040 2096; do
        "$CLANG" -O2 -c -DWF_PAD_BYTES=$pad "$R/tools/wavefront/wf_pad.c" -o "$W/bin/final_${arm}_pad_${pad}.o"
        "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info \
            -Wl,-e,wf_cc_start "$W/bin/final_${arm}_pad_${pad}.o" "$W/bin/final_${arm}_wf_cc.o" \
            -o "$W/bin/final_${arm}_buster-wf-cc-p${pad}"
    done
done

readelf -SW "$W/bin/final_base_wf_cc.o" > "$W/logs/readelf_base_wf_cc.txt"
readelf -SW "$W/bin/final_head_wf_cc.o" > "$W/logs/readelf_head_wf_cc.txt"
python3 - "$W/logs/readelf_base_wf_cc.txt" "$W/logs/readelf_head_wf_cc.txt" <<'PY' | tee "$W/logs/section_diff.txt"
import sys, re
def parse(path):
    out = {}
    for line in open(path):
        m = re.match(r"\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)", line)
        if m and m.group(1).startswith(".text"):
            out[m.group(1)] = int(m.group(2), 16)
    return out
b, h = parse(sys.argv[1]), parse(sys.argv[2])
keys = sorted(set(b) | set(h))
print(f"{'section':<24} {'base_B':>10} {'head_B':>10} {'delta_B':>10}")
for k in keys:
    bv, hv = b.get(k, 0), h.get(k, 0)
    print(f"{k:<24} {bv:>10} {hv:>10} {hv-bv:>+10}")
for k in (".text.wf_hot_fe", ".text.wf_hot_be", ".text.wf_hot_enc", ".text.wf_warm_fe", ".text.wf_warm_be"):
    assert h.get(k, 0) - b.get(k, 0) == 0, f"{k} GREW!"
PY

nm -u "$W/bin/final_head_wf_cc.o" | awk 'NR == FNR { if ($0 != "" && $0 !~ /^#/) allowed[$0] = 1; next } !($2 in allowed) { print $2 }' "$W/head/tools/wavefront/wf_cc_glibc.allow" - > "$W/logs/head_wf_cc_undef.txt"
if [ -s "$W/logs/head_wf_cc_undef.txt" ]; then
    echo "FAIL: unexpected glibc symbols:"
    cat "$W/logs/head_wf_cc_undef.txt"
    exit 1
fi
echo "nm -u check: 0 unexpected symbols (PASS)"
