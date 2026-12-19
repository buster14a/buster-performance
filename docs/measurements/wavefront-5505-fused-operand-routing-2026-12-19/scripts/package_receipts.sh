#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/5505-agy"
BIN="$WORK/bin"
RAW="$WORK/raw"
OUT="$WORK/out"
mkdir -p "$OUT"

# 1. Part 1 summary
python3 "$WORK/scripts/summarize_part1.py" > "$OUT/part1_summary.txt"

# 2. Part 2a (sqlite3: stock, pA, pB, pC) summary
python3 "$WORK/scripts/summarize_corpus.py" "$RAW/part2/sqlite3" "$BIN" stock,pA,pB,pC stock,pA,pB,pC 0,1040,2096 > "$OUT/part2a_sqlite3_summary.txt"

# 3. Part 2b summaries (sqlite3, raddbg, lnk, lua33, musl1336)
cp -f "$RAW/part2b/sqlite3/summary.txt" "$OUT/part2b_sqlite3_summary.txt"
python3 "$WORK/scripts/summarize_corpus.py" "$RAW/part2b/raddbg" "$BIN" stock,pA,pA2,pB2,pC stock,pA2,pB2,pC 0,1040,2096 > "$OUT/part2b_raddbg_summary.txt"
cp -f "$RAW/part2b/lnk/summary.txt" "$OUT/part2b_lnk_summary.txt"
cp -f "$RAW/part2b/lua33/summary.txt" "$OUT/part2b_lua33_summary.txt"
cp -f "$RAW/part2b/musl1336/summary.txt" "$OUT/part2b_musl1336_summary.txt"

# 4. Exact unified diffs of prototypes against clean origin/main (3d1ccd6000c4884f1468cffc7734a507cfb3286a)
diff -ruN "$WORK/src/src/buster/compiler/c_wavefront_lower.c" "$WORK/src_p2/src/buster/compiler/c_wavefront_lower.c" > "$OUT/proto_p2_lower.diff" || true
diff -ruN "$WORK/src/src/buster/compiler/c_wavefront_lower.c" "$WORK/src_p2b/src/buster/compiler/c_wavefront_lower.c" > "$OUT/proto_p2b_lower.diff" || true

# 5. Host & toolchain provenance
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
{
  echo "date_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "issue=https://github.com/buster14a/buster/issues/5505"
  echo "base_commit=3d1ccd6000c4884f1468cffc7734a507cfb3286a"
  echo "hostname=$(hostname)"
  echo "kernel=$(uname -a)"
  echo "cpu_model=$(lscpu | awk -F: '/Model name/{gsub(/^ +/,"",$2); print $2}')"
  echo "cpu2_governor=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo unknown)"
  echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo unknown)"
  echo "perf_event_paranoid=$(cat /proc/sys/kernel/perf_event_paranoid 2>/dev/null || echo unknown)"
  echo "clang_path=$CLANG"
  echo "clang_version=$("$CLANG" --version | head -n 1)"
  echo "session_id=49ef61b8-2385-461a-8cb0-345db1bea30d"
} > "$OUT/provenance.txt"

cat "$OUT/provenance.txt"
echo "=== PART 1 SUMMARY ==="
cat "$OUT/part1_summary.txt"
