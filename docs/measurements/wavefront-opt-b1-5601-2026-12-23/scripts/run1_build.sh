#!/usr/bin/env bash
set -euo pipefail
W="$HOME/buster-fast-bench/5601-ag/bench"
INP="$HOME/buster-fast-bench/5601-ag/inputs"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
OBJDUMP="$(command -v llvm-objdump || command -v objdump)"
mkdir -p "$W/bin" "$W/meta" "$W/logs" "$W/dumps" "$W/perf" "$W/bench_out"

{
    echo "=== BEFORE ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} > "$W/logs/run1_env.log"

readarray -d '' HOST_FLAGS < <(cd "$W/head" && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
read -ra WFCC_FLAGS < <(awk '$1=="buster-wf-cc" && $2=="compile" { $1=""; $2=""; print }' "$W/head/tools/wavefront/drivers.flags")

{
    "$CLANG" --version | head -n 2
    uname -a
    lscpu | grep -E "Model name|CPU\(s\)|L1|L2|L3" || true
    cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null | sed 's/^/governor=/' || true
    echo "host_flags=${HOST_FLAGS[*]}"
    echo "wfcc_flags=${WFCC_FLAGS[*]}"
    echo "base_sha=c8dac4c"
    echo "head_sha=67d4f88"
} > "$W/meta/env.txt"

# Generate exact lua33.list (33 units) and musl1336.list (1,336 units matching wf_collect_musl_files)
ls -1 "$INP/lua/src/"*.c | grep -vE '/(luac|onelua)\.c$' | sort > "$W/meta/lua33.list"
python3 - "$CORP/libc/musl/src" "$W/meta/musl1336.list" <<'PY'
import os, sys
src, outp = sys.argv[1], sys.argv[2]
subdirs = sorted(d for d in os.listdir(src) if not d.startswith('.') and os.path.isdir(os.path.join(src, d)))
seen, files = set(), []
for p in (0, 1):
    for sd in subdirs:
        d = os.path.join(src, sd, 'x86_64') if p == 0 else os.path.join(src, sd)
        if not os.path.isdir(d):
            continue
        for f in sorted(x for x in os.listdir(d) if x.endswith('.c')):
            if f not in seen:
                seen.add(f)
                files.append(os.path.join(d, f))
with open(outp, 'w') as fp:
    for f in files:
        fp.write(f + '\n')
print(f"musl list count: {len(files)}")
PY
wc -l "$W/meta/lua33.list" "$W/meta/musl1336.list"

# Build wf_bench
"$CLANG" -O2 -Wall -Wextra -Werror "$W/head/tools/wavefront/wf_bench.c" -o "$W/bin/wf_bench" -lm

# Build pad objects (0, 512, 1024 B) shifting .text and all named hot/cold sections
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
.section .text.wf_opt_b1_cold,"ax",@progbits
.space ${pad}, 0xcc
.section .text.wf_opt_ssa,"ax",@progbits
.space ${pad}, 0xcc
ASM
    "$CLANG" -c "$W/bin/pad_b1_${pad}.s" -o "$W/bin/pad_b1_${pad}.o"
    "$CLANG" -O2 -c -DWF_PAD_BYTES="$pad" "$W/base/tools/wavefront/wf_pad.c" -o "$W/bin/pad_cc_${pad}.o"
done

# 1. -O0 buster-wf-cc bit-identity proof (base vs head)
for arm in base head; do
    "$CLANG" "${HOST_FLAGS[@]}" "${WFCC_FLAGS[@]}" -I"$W/$arm/src" -c \
        "$W/$arm/tools/wavefront/wf_cc.c" -o "$W/bin/${arm}_wf_cc.o"
    readelf -SW "$W/bin/${arm}_wf_cc.o" > "$W/meta/readelf_wf_cc_${arm}.txt"
    nm -u "$W/bin/${arm}_wf_cc.o" | sort > "$W/meta/nmu_wf_cc_${arm}.txt"
    "$CLANG" "${HOST_FLAGS[@]}" "${WFCC_FLAGS[@]}" -I"$W/$arm/src" -DBUSTER_WF_OPT_MAIN=1 -c \
        "$W/$arm/tools/wavefront/wf_opt_cc.c" -o "$W/bin/${arm}_wf_opt_cc.o"
    readelf -SW "$W/bin/${arm}_wf_opt_cc.o" > "$W/meta/readelf_wf_opt_cc_${arm}.txt"
    nm -u "$W/bin/${arm}_wf_opt_cc.o" | sort > "$W/meta/nmu_wf_opt_cc_${arm}.txt"
done
for pad in 0 512 1024; do
    "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
        "$W/bin/pad_cc_${pad}.o" "$W/bin/head_wf_cc.o" -o "$W/bin/wf_cc_p${pad}"
done

sha256sum "$W/bin/base_wf_cc.o" "$W/bin/head_wf_cc.o" | tee "$W/meta/wf_cc_sha256.txt"
diff -u "$W/meta/nmu_wf_cc_base.txt" "$W/meta/nmu_wf_cc_head.txt" > "$W/meta/nmu_wf_cc_diff.txt" || true

# Check vzeroupper in .text.wf_opt_b1 and .text.wf_opt_ssa
{
    for arm in base head; do
        v1=$("$OBJDUMP" -d -j .text.wf_opt_b1 "$W/bin/${arm}_wf_opt_cc.o" | grep -c vzeroupper || true)
        v2=$("$OBJDUMP" -d -j .text.wf_opt_ssa "$W/bin/${arm}_wf_opt_cc.o" | grep -c vzeroupper || true)
        echo "${arm}_wf_opt_cc.o: vzeroupper(.text.wf_opt_b1)=${v1} vzeroupper(.text.wf_opt_ssa)=${v2}"
    done
} | tee "$W/meta/vzeroupper.txt"

# 2. M1a wf_opt_ir_test (head, Release znver5)
"$CLANG" -O3 "${HOST_FLAGS[@]}" -fno-strict-aliasing -DNDEBUG -I"$W/head/src" \
    "$W/head/tools/wavefront/wf_opt_test.c" -DBUSTER_WF_OPT_TEST_METRICS=1 -o "$W/bin/wf_opt_test" -lm

# 3. buster-wf (--perf-stages) on head
"$CLANG" -O3 "${HOST_FLAGS[@]}" -fno-strict-aliasing -Wall -Wextra -Werror -I"$W/head/src" \
    "$W/head/tools/wavefront/wf_driver.c" -o "$W/bin/head_buster_wf" -lm

# 4. B1 test binaries (base vs head, Release znver5, 3 placements) & B2 test binaries
for arm in base head; do
    "$CLANG" -O3 "${HOST_FLAGS[@]}" -fno-strict-aliasing -DNDEBUG -g -I"$W/$arm/src" -c \
        "$W/$arm/tools/wavefront/wf_opt_b1_test.c" -o "$W/bin/${arm}_b1.o"
    readelf -SW "$W/bin/${arm}_b1.o" > "$W/meta/readelf_${arm}_b1.txt"
    for pad in 0 512 1024; do
        "$CLANG" "$W/bin/pad_b1_${pad}.o" "$W/bin/${arm}_b1.o" -o "$W/bin/${arm}_p${pad}" -lm
    done
    "$CLANG" -O3 "${HOST_FLAGS[@]}" -fno-strict-aliasing -DNDEBUG -I"$W/$arm/src" \
        "$W/$arm/tools/wavefront/wf_opt_b2_test.c" -o "$W/bin/${arm}_b2" -lm
done

python3 - "$W/meta/readelf_wf_cc_base.txt" "$W/meta/readelf_wf_cc_head.txt" \
    "$W/meta/readelf_wf_opt_cc_base.txt" "$W/meta/readelf_wf_opt_cc_head.txt" \
    "$W/meta/readelf_base_b1.txt" "$W/meta/readelf_head_b1.txt" <<'PY' | tee "$W/meta/sections_summary.txt"
import sys, re
def parse(p):
    d = {}
    for l in open(p):
        m = re.search(r'(\.text\S*)\s+PROGBITS\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)', l)
        if m: d[m.group(1)] = int(m.group(2), 16)
    return d
cb, ch, ob, oh, b1b, b1h = [parse(p) for p in sys.argv[1:7]]
print("=== -O0 wf_cc.o section delta (base vs head) ===")
for k in sorted(set(cb) | set(ch)):
    bv, hv = cb.get(k, 0), ch.get(k, 0)
    print(f"  {k:24s}: base={bv:7d} head={hv:7d} delta={hv-bv:+7d}")
print("\n=== wf_opt_cc.o .text* sections (base vs head) ===")
for k in sorted(set(ob) | set(oh)):
    v1, v2 = ob.get(k, 0), oh.get(k, 0)
    print(f"  {k:24s}: base={v1:7d} ({v1/1024:5.2f} KiB)  head={v2:7d} ({v2/1024:5.2f} KiB)  diff={v2-v1:+7d}")
print("\n=== wf_opt_b1_test.o .text* sections (base vs head) ===")
for k in sorted(set(b1b) | set(b1h)):
    v1, v2 = b1b.get(k, 0), b1h.get(k, 0)
    print(f"  {k:24s}: base={v1:7d} ({v1/1024:5.2f} KiB)  head={v2:7d} ({v2/1024:5.2f} KiB)  diff={v2-v1:+7d}")
PY

{
    echo "=== AFTER ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} >> "$W/logs/run1_env.log"
echo "RUN1_BUILD_OK"
