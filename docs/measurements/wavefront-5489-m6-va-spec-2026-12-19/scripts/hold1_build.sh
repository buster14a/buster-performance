#!/usr/bin/env bash
set -euo pipefail
W=$HOME/buster-fast-bench/5489-m6-agy
CL=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang

{
    echo "=== HOST PROVENANCE ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    uname -a
    "$CL" --version | head -n 2
    echo "cpu2_gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor)"
    echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online)"
    echo "loadavg=$(cat /proc/loadavg)"
    cat "$W/commits.txt"
} | tee "$W/logs/host_provenance.txt"

for arm in base head; do
    R="$W/$arm"
    echo "== Building $arm wf_cc.o =="
    "$CL" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
        -I"$R/src" -c "$R/tools/wavefront/wf_cc.c" -o "$W/bin/${arm}_wf_cc.o"
    for pad in 0 1040 2096; do
        "$CL" -O2 -c -DWF_PAD_BYTES=$pad "$R/tools/wavefront/wf_pad.c" -o "$W/bin/${arm}_pad_${pad}.o"
        "$CL" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info \
            -Wl,-e,wf_cc_start "$W/bin/${arm}_pad_${pad}.o" "$W/bin/${arm}_wf_cc.o" \
            -o "$W/bin/${arm}_buster-wf-cc-p${pad}"
        nm -nS "$W/bin/${arm}_buster-wf-cc-p${pad}" | grep -E ' (wf_text_pad|wf_pp_|wf_lex_|wf_parse_|wf_eval_|wf_be_|wf_cc_)' > "$W/logs/nm_${arm}_p${pad}.txt" || true
    done
    echo "== Building $arm buster-wf =="
    "$CL" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
        -I"$R/src" "$R/tools/wavefront/wf_driver.c" -o "$W/bin/${arm}_buster-wf" -lm
done

echo "== Building tools from head =="
"$CL" -O2 -Wall -Wextra -Werror "$W/head/tools/wavefront/wf_bench.c" -o "$W/bin/wf_bench" -lm
"$CL" -O2 -Wall -Wextra -Werror "$W/head/tools/wavefront/wf_gates.c" -o "$W/bin/wf_gates" -lm
"$W/bin/wf_bench" --self-test | tee "$W/logs/wf_bench_selftest.txt"

echo "== readelf -SW base vs head wf_cc.o =="
readelf -SW "$W/bin/base_wf_cc.o" > "$W/logs/readelf_base_wf_cc.txt"
readelf -SW "$W/bin/head_wf_cc.o" > "$W/logs/readelf_head_wf_cc.txt"
python3 - "$W/logs/readelf_base_wf_cc.txt" "$W/logs/readelf_head_wf_cc.txt" << 'PY' | tee "$W/logs/section_diff.txt"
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
assert h.get(".text.wf_hot_fe", 0) - b.get(".text.wf_hot_fe", 0) == 0, "HOT FE GREW!"
assert h.get(".text.wf_hot_be", 0) - b.get(".text.wf_hot_be", 0) == 0, "HOT BE GREW!"
PY

echo "== nm -u head wf_cc.o vs wf_cc_glibc.allow =="
nm -u "$W/bin/head_wf_cc.o" | awk 'NR == FNR { if ($0 != "" && $0 !~ /^#/) allowed[$0] = 1; next } !($2 in allowed) { print $2 }' "$W/head/tools/wavefront/wf_cc_glibc.allow" - > "$W/logs/head_wf_cc_undef.txt"
if [ -s "$W/logs/head_wf_cc_undef.txt" ]; then
    echo "FAIL: unexpected glibc symbols:"
    cat "$W/logs/head_wf_cc_undef.txt"
    exit 1
fi
echo "nm -u check: 0 unexpected symbols (PASS)"
