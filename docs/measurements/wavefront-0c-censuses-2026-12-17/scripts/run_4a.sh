#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/0c-censuses-agy"
BIN="$DIR/bin"
RES="$DIR/results/4a"
TMP="/dev/shm/wf_0c_4a_$$"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"

mkdir -p "$RES" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-0c-censuses
  EXCLUSIVE_TITLE="Wavefront 0C Sub-Census 4A (#5313 memmove)"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5313"
)

SQ_FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
RAD_DBG_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_BIN_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_LNK_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")

# 1. Memmove byte/call census + SHA-256 bit-identity verification (1 lock per corpus)
run_mm_one() {
  local name="$1"; shift
  echo "=== 4A MM CENSUS [$name] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 90 bash -c '
    set -euo pipefail
    STOCK="$1"; MM="$2"; TMP="$3"; RES="$4"; NAME="$5"; shift 5
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    ok=0
    for try in 1 2; do
      rm -f "$TMP/${NAME}_s.o" "$TMP/${NAME}_m.o" "$RES/mm_${NAME}.raw"
      taskset -c 2 "$STOCK" "$@" -o "$TMP/${NAME}_s.o"
      taskset -c 2 "$MM" "$@" -o "$TMP/${NAME}_m.o" 2> "$RES/mm_${NAME}.raw"
      if cmp -s "$TMP/${NAME}_s.o" "$TMP/${NAME}_m.o"; then
        ok=1; break
      fi
      echo "[retry $try] $NAME differed (possible __TIME__ tick)"
    done
    if [ "$ok" != 1 ]; then echo "BIT_ID FAIL: $NAME" >&2; exit 1; fi
    echo "BIT_ID OK: $NAME ($(stat -c%s "$TMP/${NAME}_s.o") B, sha256=$(sha256sum "$TMP/${NAME}_s.o" | awk "{print \$1}"))"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$BIN/buster-wf-cc" "$BIN/buster-wf-cc-mm" "$TMP" "$RES" "$name" "$@" | tee "$RES/bitid_${name}.log"
}

run_mm_one raddbg "${RAD_DBG_FLAGS[@]}" "$RAD/src/raddbg/raddbg_main.c"
run_mm_one radbin "${RAD_BIN_FLAGS[@]}" "$RAD/src/radbin/radbin_main.c"
run_mm_one lnk    "${RAD_LNK_FLAGS[@]}" "$RAD/src/linker/lnk.c"
run_mm_one sqlite3 "${SQ_FLAGS[@]}" "$CORP/sqlite/sqlite3.c"

# Summarize memmove byte/call counts offline (no lock needed)
python3 - "$BIN/buster-wf-cc-mm" "$RES/mm_raddbg.raw" "$RES/mm_radbin.raw" "$RES/mm_lnk.raw" "$RES/mm_sqlite3.raw" <<'PY' | tee "$RES/memmove_bytes_summary.txt"
import sys, subprocess, collections

binary = sys.argv[1]
for path in sys.argv[2:]:
    rows = [l.split() for l in open(path) if l.startswith('mm ')]
    addrs = ['0x' + r[1] for r in rows]
    # Outermost symbol + source line
    out1 = subprocess.run(['addr2line', '-f', '-e', binary] + addrs, capture_output=True, text=True, check=True).stdout.splitlines()
    # Full inline chain per address
    by_site = collections.defaultdict(lambda: [0, 0])
    by_fn = collections.defaultdict(lambda: [0, 0])
    tot_calls = tot_bytes = 0
    for i, r in enumerate(rows):
        fn = out1[2 * i]
        loc = out1[2 * i + 1].split('/')[-1]
        c, b = int(r[2]), int(r[3])
        by_site[f"{fn} ({loc})"][0] += c
        by_site[f"{fn} ({loc})"][1] += b
        by_fn[fn][0] += c
        by_fn[fn][1] += b
        tot_calls += c
        tot_bytes += b
    name = path.split('/')[-1]
    print(f"== {name}: {tot_calls} calls, {tot_bytes} B ({tot_bytes/1e6:.3f} MB) ==")
    print("  -- By function (top 15) --")
    for k, (c, b) in sorted(by_fn.items(), key=lambda kv: -kv[1][1])[:15]:
        print(f"    {b:10d} B ({b/1e6:7.3f} MB, {100.0*b/max(1,tot_bytes):5.2f}%)  {c:8d} calls  {k}")
    print("  -- By call site (top 15) --")
    for k, (c, b) in sorted(by_site.items(), key=lambda kv: -kv[1][1])[:15]:
        print(f"    {b:10d} B ({b/1e6:7.3f} MB, {100.0*b/max(1,tot_bytes):5.2f}%)  {c:8d} calls  {k}")
PY

# 2. Stock Release LBR call-graph cycle attribution on raddbg, radbin, lnk (1 lock per corpus)
run_lbr_one() {
  local name="$1"; local reps="$2"; shift 2
  echo "=== 4A LBR PERF [$name, reps=$reps] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    CC="$1"; TMP="$2"; RES="$3"; NAME="$4"; REPS="$5"; shift 5
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    echo "--- perf stat -r 10 (stock Release buster-wf-cc) ---"
    taskset -c 2 perf stat -r 10 -e cycles:u,cycles:k,instructions:u,L1-dcache-load-misses:u -- \
      "$CC" "$@" -o "$TMP/ps_${NAME}.o" 2>&1
    PFILE="$TMP/lbr_${NAME}.data"
    taskset -c 2 perf record -q -o "$PFILE" -e cycles:u --call-graph lbr -c 25013 -- \
      bash -c "for i in \$(seq 1 $REPS); do \"\$@\"; done" _ "$CC" "$@" -o "$TMP/pr_${NAME}.o"
    echo "--- perf report --stdio --no-children --sort symbol --show-total-period (top 40) ---"
    perf report -i "$PFILE" --stdio --no-children --percent-limit 0.05 --sort symbol --show-total-period 2>/dev/null | head -n 60
    echo "--- perf report --stdio --no-children -S memmove,memcpy -g fractal,0.01,caller --show-total-period ---"
    perf report -i "$PFILE" --stdio --no-children -S memmove,memcpy -g fractal,0.01,caller --show-total-period 2>/dev/null | head -n 120
    echo "--- perf report --stdio --no-children -S memmove,memcpy -g graph,0.01,caller --show-total-period ---"
    perf report -i "$PFILE" --stdio --no-children -S memmove,memcpy -g graph,0.01,caller --show-total-period 2>/dev/null | head -n 120
    rm -f "$PFILE"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$BIN/buster-wf-cc" "$TMP" "$RES" "$name" "$reps" "$@" > "$RES/lbr_${name}.txt" 2>&1
  grep -E 'cycles:u|cycles:k|memmove|memcpy|wf_inl_store_body|wf_build_elf' "$RES/lbr_${name}.txt" | head -n 45 || true
}

run_lbr_one raddbg 20 "${RAD_DBG_FLAGS[@]}" "$RAD/src/raddbg/raddbg_main.c"
run_lbr_one radbin 40 "${RAD_BIN_FLAGS[@]}" "$RAD/src/radbin/radbin_main.c"
run_lbr_one lnk    35 "${RAD_LNK_FLAGS[@]}" "$RAD/src/linker/lnk.c"

echo "=== 4A DONE ==="
