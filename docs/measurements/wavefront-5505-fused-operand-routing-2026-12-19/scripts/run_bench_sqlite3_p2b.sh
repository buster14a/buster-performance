#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/5505-agy"
BIN="$WORK/bin"
RAW="$WORK/raw/part2b/sqlite3"
mkdir -p "$RAW"
rm -f "$RAW/lbr_throttle.txt"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
TMP="/dev/shm/c5505_b_sq2b_$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

for P in 0 1040 2096; do
  "$BIN/wf_bench" --pair --cpu 2 --reps 21 --repeat 2 --raw "$RAW/pair_p${P}.tsv" -- \
    stock "$BIN/buster-wf-cc-stock-p${P}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_stock.o" \
    ::: pA2 "$BIN/buster-wf-cc-pA2-p${P}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_pA2.o" \
    ::: pB2 "$BIN/buster-wf-cc-pB2-p${P}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_pB2.o" \
    > "$RAW/pair_p${P}.txt" 2>&1
done

for arm in stock pA2 pB2; do
  exe="$BIN/buster-wf-cc-${arm}-p0"
  out="$TMP/sq_perf_${arm}.o"
  taskset -c 2 "$exe" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$out"
  taskset -c 2 perf stat -j -r 9 -e cycles:u,cycles:k,instructions:u,branch-misses:u,minor-faults \
    -o "$RAW/perfA_${arm}.json" -- "$exe" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$out"
  taskset -c 2 perf stat -j -r 9 -e L1-icache-load-misses:u,op_cache_hit_miss.op_cache_miss:u,L1-dcache-load-misses:u,r1000001a0:u \
    -o "$RAW/perfB_${arm}.json" -- "$exe" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$out"
done

for arm in stock pA2 pB2; do
  exe="$BIN/buster-wf-cc-${arm}-p0-g"
  out="$TMP/sq_lbr_${arm}.o"
  taskset -c 2 perf record -j any,u -e branch-misses:u -c 2000 -o "$RAW/lbr_${arm}.data" -- \
    bash -c "for i in 1 2 3 4 5; do $exe -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION $CORP/sqlite/sqlite3.c -o $out; done" \
    2> "$RAW/lbr_${arm}.stderr"
  perf report -i "$RAW/lbr_${arm}.data" --stdio --no-children --sort=symbol --percent-limit=0.5 > "$RAW/lbr_sym_${arm}.txt" 2>/dev/null || true
  thr=$(perf report -D -i "$RAW/lbr_${arm}.data" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
  echo "LBR_THROTTLE_${arm}=$thr" >> "$RAW/lbr_throttle.txt"
done

# Summarize paired results, 4-PMC counters, and LBR top mispredicts
python3 - "$RAW" "$BIN" <<'PY' | tee "$RAW/summary.txt"
import json, os, subprocess, sys
from collections import Counter

raw, bind = sys.argv[1], sys.argv[2]
print("=== 3-PLACEMENT PAIRED COLD TIMINGS (sqlite3.c) ===")
for P in [0, 1040, 2096]:
    print(f"--- p{P} ---")
    for line in open(f"{raw}/pair_p{P}.txt"):
        if line.strip():
            print("  " + line.rstrip())

print("\n=== 4-PMC PERF STAT (p0, 9 reps) ===")
def load_perf(arm):
    m = {}
    for p in [f"{raw}/perfA_{arm}.json", f"{raw}/perfB_{arm}.json"]:
        for line in open(p):
            d = json.loads(line)
            ev = d.get("event", "")
            val = float(d.get("counter-value", 0))
            run = float(d.get("pcnt-running", 100.0))
            m[ev] = (val, run)
    return m

st = load_perf("stock")
for arm in ["stock", "pA2", "pB2"]:
    m = load_perf(arm)
    cu, rcu = m["cycles:u"]
    ck, rck = m["cycles:k"]
    ins, rins = m["instructions:u"]
    bm, rbm = m["branch-misses:u"]
    l1i, rl1i = m["L1-icache-load-misses:u"]
    oc, roc = m["op_cache_hit_miss.op_cache_miss:u"]
    l1d, rl1d = m["L1-dcache-load-misses:u"]
    fe, rfe = m["r1000001a0:u"]
    min_run = min(rcu, rck, rins, rbm, rl1i, roc, rl1d, rfe)
    ipc = ins / cu if cu else 0
    d_cu = (cu - st["cycles:u"][0]) / 1e6
    d_ins = (ins - st["instructions:u"][0]) / 1e6
    d_bm = (bm - st["branch-misses:u"][0]) / 1e3
    d_l1i = (l1i - st["L1-icache-load-misses:u"][0]) / 1e3
    d_oc = (oc - st["op_cache_hit_miss.op_cache_miss:u"][0]) / 1e6
    d_fe = (fe - st["r1000001a0:u"][0]) / 1e6
    print(f"{arm:5s}: cyc_u={cu/1e6:6.2f}M ({d_cu:+6.2f}M) cyc_k={ck/1e6:5.2f}M ins={ins/1e6:6.2f}M ({d_ins:+6.2f}M) IPC={ipc:.3f} bmiss={bm/1e3:6.1f}K ({d_bm:+6.1f}K) L1I={l1i/1e3:5.1f}K ({d_l1i:+5.1f}K) OC={oc/1e6:5.2f}M ({d_oc:+5.2f}M) L1D={l1d/1e3:6.1f}K FE={fe/1e6:6.1f}M ({d_fe:+5.1f}M) minRun={min_run:.1f}%")

print("\n=== LBR THROTTLE ===")
print(open(f"{raw}/lbr_throttle.txt").read().strip())

print("\n=== TOP 12 ZERO-SKID LBR MISPREDICT PCs (from brstack entry[0], 5 runs) ===")
for arm in ["stock", "pA2", "pB2"]:
    out = subprocess.check_output(["perf", "script", "-i", f"{raw}/lbr_{arm}.data", "-F", "brstack"], text=True, stderr=subprocess.DEVNULL)
    c = Counter()
    tot = 0
    for line in out.splitlines():
        parts = line.strip().split()
        if not parts: continue
        # first entry in brstack is most recent branch: from/to/pred/...
        e0 = parts[0].split("/")
        if len(e0) >= 3 and e0[2] == "M":
            c[e0[0]] += 1
            tot += 1
    top = c.most_common(12)
    pcs = [pc for pc, _ in top]
    syms = subprocess.check_output(["addr2line", "-e", f"{bind}/buster-wf-cc-{arm}-p0-g", "-f", "-i"] + pcs, text=True).splitlines()
    # resolve via one-by-one for clean inline mapping
    print(f"--- {arm} (M_samples={tot}) ---")
    for pc, cnt in top:
        res = subprocess.check_output(["addr2line", "-e", f"{bind}/buster-wf-cc-{arm}-p0-g", "-f", pc], text=True).splitlines()
        fn = res[0] if len(res) > 0 else "?"
        loc = os.path.basename(res[1]) if len(res) > 1 else "?"
        print(f"  {pc} {cnt:5d} ({100.0*cnt/max(tot,1):5.2f}%)  {fn} @ {loc}")
PY
echo "BENCH_SQLITE3_P2B_OK"
