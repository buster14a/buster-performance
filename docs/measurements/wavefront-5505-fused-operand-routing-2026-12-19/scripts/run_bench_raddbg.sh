#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/5505-agy"
BIN="$WORK/bin"
RAW="$WORK/raw/part2b/raddbg"
mkdir -p "$RAW"
rm -f "$RAW/lbr_throttle.txt"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
SRC="$RAD/src/raddbg/raddbg_main.c"
TMP="/dev/shm/c5505_b_rad_$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

for P in 0 1040 2096; do
  "$BIN/wf_bench" --pair --cpu 2 --reps 11 --repeat 2 --raw "$RAW/pair_p${P}.tsv" -- \
    stock "$BIN/buster-wf-cc-stock-p${P}" "${RADF[@]}" "$SRC" -o "$TMP/rad_stock.o" \
    ::: pA  "$BIN/buster-wf-cc-pA-p${P}"  "${RADF[@]}" "$SRC" -o "$TMP/rad_pA.o" \
    ::: pA2 "$BIN/buster-wf-cc-pA2-p${P}" "${RADF[@]}" "$SRC" -o "$TMP/rad_pA2.o" \
    ::: pB2 "$BIN/buster-wf-cc-pB2-p${P}" "${RADF[@]}" "$SRC" -o "$TMP/rad_pB2.o" \
    ::: pC  "$BIN/buster-wf-cc-pC-p${P}"  "${RADF[@]}" "$SRC" -o "$TMP/rad_pC.o" \
    > "$RAW/pair_p${P}.txt" 2>&1
done

for arm in stock pA pA2 pB2 pC; do
  exe="$BIN/buster-wf-cc-${arm}-p0"
  out="$TMP/rad_perf_${arm}.o"
  taskset -c 2 "$exe" "${RADF[@]}" "$SRC" -o "$out"
  taskset -c 2 perf stat -j -r 5 -e cycles:u,cycles:k,instructions:u,branch-misses:u,minor-faults \
    -o "$RAW/perfA_${arm}.json" -- "$exe" "${RADF[@]}" "$SRC" -o "$out"
  taskset -c 2 perf stat -j -r 5 -e L1-icache-load-misses:u,op_cache_hit_miss.op_cache_miss:u,L1-dcache-load-misses:u,r1000001a0:u \
    -o "$RAW/perfB_${arm}.json" -- "$exe" "${RADF[@]}" "$SRC" -o "$out"
done

for arm in stock pA2 pB2 pC; do
  exe="$BIN/buster-wf-cc-${arm}-p0-g"
  out="$TMP/rad_lbr_${arm}.o"
  taskset -c 2 perf record -j any,u -e branch-misses:u -c 4000 -o "$RAW/lbr_${arm}.data" -- \
    bash -c "for i in 1 2 3; do $exe ${RADF[*]@Q} $SRC -o $out; done" \
    2> "$RAW/lbr_${arm}.stderr"
  perf report -i "$RAW/lbr_${arm}.data" --stdio --no-children --sort=symbol --percent-limit=0.5 > "$RAW/lbr_sym_${arm}.txt" 2>/dev/null || true
  thr=$(perf report -D -i "$RAW/lbr_${arm}.data" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
  echo "LBR_THROTTLE_${arm}=$thr" >> "$RAW/lbr_throttle.txt"
done

python3 - "$RAW" "$BIN" <<'PY' | tee "$RAW/summary.txt"
import json, os, subprocess, sys
from collections import Counter

raw, bind = sys.argv[1], sys.argv[2]
print("=== 3-PLACEMENT PAIRED COLD TIMINGS (raddbg_main.c) ===")
for P in [0, 1040, 2096]:
    print(f"--- p{P} ---")
    for line in open(f"{raw}/pair_p{P}.txt"):
        if line.strip(): print("  " + line.rstrip())

print("\n=== 4-PMC PERF STAT (p0, 5 reps) ===")
def load_perf(arm):
    m = {}
    for p in [f"{raw}/perfA_{arm}.json", f"{raw}/perfB_{arm}.json"]:
        for line in open(p):
            d = json.loads(line)
            m[d.get("event", "")] = (float(d.get("counter-value", 0)), float(d.get("pcnt-running", 100.0)))
    return m

st = load_perf("stock")
for arm in ["stock", "pA", "pA2", "pB2", "pC"]:
    m = load_perf(arm)
    cu, rcu = m["cycles:u"]; ck, rck = m["cycles:k"]
    ins, rins = m["instructions:u"]; bm, rbm = m["branch-misses:u"]
    l1i, rl1i = m["L1-icache-load-misses:u"]; oc, roc = m["op_cache_hit_miss.op_cache_miss:u"]
    l1d, rl1d = m["L1-dcache-load-misses:u"]; fe, rfe = m["r1000001a0:u"]
    min_run = min(rcu, rck, rins, rbm, rl1i, roc, rl1d, rfe)
    print(f"{arm:5s}: cyc_u={cu/1e6:6.2f}M ({(cu-st[\"cycles:u\"][0])/1e6:+6.2f}M) cyc_k={ck/1e6:5.2f}M ins={ins/1e6:6.2f}M ({(ins-st[\"instructions:u\"][0])/1e6:+6.2f}M) IPC={ins/cu:.3f} bmiss={bm/1e3:6.1f}K ({(bm-st[\"branch-misses:u\"][0])/1e3:+6.1f}K) L1I={l1i/1e3:5.1f}K ({(l1i-st[\"L1-icache-load-misses:u\"][0])/1e3:+5.1f}K) OC={oc/1e6:5.2f}M ({(oc-st[\"op_cache_hit_miss.op_cache_miss:u\"][0])/1e6:+5.2f}M) L1D={l1d/1e3:6.1f}K FE={fe/1e6:6.1f}M ({(fe-st[\"r1000001a0:u\"][0])/1e6:+5.1f}M) minRun={min_run:.1f}%")

print("\n=== LBR THROTTLE ===")
print(open(f"{raw}/lbr_throttle.txt").read().strip())

print("\n=== TOP 10 ZERO-SKID LBR MISPREDICT PCs (raddbg_main.c) ===")
for arm in ["stock", "pA2", "pB2", "pC"]:
    out = subprocess.check_output(["perf", "script", "-i", f"{raw}/lbr_{arm}.data", "-F", "brstack"], text=True, stderr=subprocess.DEVNULL)
    c = Counter(); tot = 0
    for line in out.splitlines():
        parts = line.strip().split()
        if not parts: continue
        e0 = parts[0].split("/")
        if len(e0) >= 3 and e0[2] == "M": c[e0[0]] += 1; tot += 1
    print(f"--- {arm} (M_samples={tot}) ---")
    for pc, cnt in c.most_common(10):
        res = subprocess.check_output(["addr2line", "-e", f"{bind}/buster-wf-cc-{arm}-p0-g", "-f", pc], text=True).splitlines()
        fn = res[0] if len(res) > 0 else "?"
        loc = os.path.basename(res[1]) if len(res) > 1 else "?"
        print(f"  {pc} {cnt:5d} ({100.0*cnt/max(tot,1):5.2f}%)  {fn} @ {loc}")
PY
echo "BENCH_RADDBG_OK"
