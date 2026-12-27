#!/usr/bin/env bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/6180-agy"
B="$ROOT/buster"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LLVM_BIN="$(dirname "$CLANG")"
BIN4="$ROOT/work/hold4_bins"
OUT="$ROOT/results"
mkdir -p "$OUT"

run_rss() {
  python3 -c '
import os, resource, subprocess, sys
r = subprocess.run(sys.argv[1:], check=True)
u = resource.getrusage(resource.RUSAGE_CHILDREN)
print(f"  RUSAGE rss_kb={u.ru_maxrss} minflt={u.ru_minflt} majflt={u.ru_majflt} utime={u.ru_utime:.4f} stime={u.ru_stime:.4f}")
' "$@"
}

echo "=== 1. SMALL-UNIT BATCHES (exact lua33 33u & musl1336 1336u + single-TU fixed cost) ==="
{
  LUA_DIR="$ROOT/wavefront-inputs/lua/src"
  mapfile -t LUA_SRCS < <(find "$LUA_DIR" -maxdepth 1 -name '*.c' ! -name 'luac.c' | sort)
  LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I"$LUA_DIR" -c)
  echo "--- lua33 batch (${#LUA_SRCS[@]} units) ---"
  for mode in plain dbg; do
    flag=$([ "$mode" = dbg ] && echo "-g" || echo "-g0")
    rm -rf /tmp/h4-lua && mkdir -p /tmp/h4-lua
    echo "  [lua33 $mode NEW 1x]"
    (cd /tmp/h4-lua && taskset -c 2 perf stat -e cycles,cycles:u,cycles:k,instructions,minor-faults \
      "$BIN4/cc-e2e" $flag "${LUA_FLAGS[@]}" "${LUA_SRCS[@]}" 2>&1) | grep -E "cycles|instructions|minor-faults|seconds time elapsed"
    echo "  lua33_$mode total_o_bytes=$(du -sb /tmp/h4-lua | awk '{print $1}') count=$(ls /tmp/h4-lua/*.o | wc -l)"
    echo "  [lua33 $mode EXISTING 5x]"
    (cd /tmp/h4-lua && taskset -c 2 perf stat -r 5 -e cycles,cycles:u,cycles:k,instructions,minor-faults \
      "$BIN4/cc-e2e" $flag "${LUA_FLAGS[@]}" "${LUA_SRCS[@]}" 2>&1) | grep -E "cycles|instructions|minor-faults|seconds time elapsed"
    (cd /tmp/h4-lua && run_rss "$BIN4/cc-e2e" $flag "${LUA_FLAGS[@]}" "${LUA_SRCS[@]}")
    rm -rf /tmp/h4-lua
  done

  MUSL_ROOT="$ROOT/wavefront-inputs/corpus/libc/musl"
  MUSL_GEN="$ROOT/wavefront-inputs/corpus/musl-generated"
  mapfile -t MUSL_SRCS < <(python3 -c '
import os, sys
root = sys.argv[1]
parts = sorted(d for d in os.listdir(root) if os.path.isdir(os.path.join(root, d)))
seen, out = set(), []
for sub in ("/x86_64", ""):
    for p in parts:
        d = os.path.join(root, p) + sub
        if os.path.isdir(d):
            for f in sorted(os.listdir(d)):
                if f.endswith(".c") and f not in seen:
                    seen.add(f); out.append(os.path.join(d, f))
print("\n".join(out))
' "$MUSL_ROOT/src")
  MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I"$MUSL_ROOT/arch/x86_64" -I"$MUSL_ROOT/arch/generic" \
    -I"$MUSL_GEN/obj/src/internal" -I"$MUSL_ROOT/src/include" -I"$MUSL_ROOT/src/internal" \
    -I"$MUSL_GEN/obj/include" -I"$MUSL_ROOT/include" -c)
  echo "--- musl1336 batch (${#MUSL_SRCS[@]} units) ---"
  for mode in plain dbg; do
    flag=$([ "$mode" = dbg ] && echo "-g" || echo "-g0")
    rm -rf /tmp/h4-musl && mkdir -p /tmp/h4-musl
    echo "  [musl1336 $mode NEW 1x]"
    (cd /tmp/h4-musl && taskset -c 2 perf stat -e cycles,cycles:u,cycles:k,instructions,minor-faults \
      "$BIN4/cc-e2e" $flag "${MUSL_FLAGS[@]}" "${MUSL_SRCS[@]}" 2>&1) | grep -E "cycles|instructions|minor-faults|seconds time elapsed"
    echo "  musl1336_$mode total_o_bytes=$(du -sb /tmp/h4-musl | awk '{print $1}') count=$(ls /tmp/h4-musl/*.o | wc -l)"
    echo "  [musl1336 $mode EXISTING 3x]"
    (cd /tmp/h4-musl && taskset -c 2 perf stat -r 3 -e cycles,cycles:u,cycles:k,instructions,minor-faults \
      "$BIN4/cc-e2e" $flag "${MUSL_FLAGS[@]}" "${MUSL_SRCS[@]}" 2>&1) | grep -E "cycles|instructions|minor-faults|seconds time elapsed"
    (cd /tmp/h4-musl && run_rss "$BIN4/cc-e2e" $flag "${MUSL_FLAGS[@]}" "${MUSL_SRCS[@]}")
    rm -rf /tmp/h4-musl
  done

  echo "--- Single small-unit per-process fixed cost (20 reps) ---"
  for sf in "$MUSL_ROOT/src/string/strlen.c" "$MUSL_ROOT/src/stdio/vfprintf.c" "$LUA_DIR/lvm.c"; do
    bn=$(basename "$sf")
    if [[ "$sf" == *musl* ]]; then
      uflags=("${MUSL_FLAGS[@]}")
    else
      uflags=("${LUA_FLAGS[@]}")
    fi
    echo "  unit=$bn ($(stat -c%s "$sf") B)"
    for mode in plain dbg; do
      flag=$([ "$mode" = dbg ] && echo "-g" || echo "-g0")
      rm -f /tmp/h4-small.o
      taskset -c 2 perf stat -r 20 -e cycles,instructions,minor-faults \
        "$BIN4/cc-e2e" $flag "${uflags[@]}" "$sf" -o /tmp/h4-small.o 2>&1 | \
        grep -E "cycles|instructions|minor-faults|seconds time elapsed" | sed "s/^/    [$mode] /"
      run_rss "$BIN4/cc-e2e" $flag "${uflags[@]}" "$sf" -o /tmp/h4-small.o | sed "s/^/    [$mode] /"
      echo "    [$mode] out_bytes=$(stat -c%s /tmp/h4-small.o)"
      rm -f /tmp/h4-small.o
    done
  done
} | tee "$OUT/h4_small_units.txt"

echo "=== 2. VERIFY ALL 7 COMPACT DWARF5 VARIANTS (incl. line_m1_6 + RADBIN RDI CONTENT) ==="
PATH="$LLVM_BIN:$PATH" python3 "$ROOT/work/scripts/check_compact_dwarf5.py" \
  --buster-ld "$B/build/buster-ld" --radbin "$ROOT/radbin_exe" | tee "$OUT/compat_buster_ld_radbin.txt"

echo "=== 3. SYMBOL-LEVEL PERF PROFILE (cycles:u & branch-misses: plain vs dbg-live vs dbg-161k) ==="
SQ="$ROOT/wavefront-inputs/corpus/sqlite/sqlite3.c"
{
  "$BIN4/cc-e2e" -w -c "$SQ" -o /tmp/h4-prof-p.o
  "$BIN4/cc-e2e" -g -w -c "$SQ" -o /tmp/h4-prof-d.o
  "$BIN4/cc-e2e-161k" -g -w -c "$SQ" -o /tmp/h4-prof-161.o
  for entry in \
    "plain|$BIN4/cc-e2e||/tmp/h4-prof-p.o" \
    "dbg-live|$BIN4/cc-e2e|-g|/tmp/h4-prof-d.o" \
    "dbg-161k|$BIN4/cc-e2e-161k|-g|/tmp/h4-prof-161.o"; do
    IFS='|' read -r nm bin flg outo <<< "$entry"
    echo "--- PROFILE $nm (cycles:u, 10x loop) ---"
    taskset -c 2 perf record -e cycles:u -F 9999 -o /tmp/h4.perf -- bash -c "for i in 1 2 3 4 5 6 7 8 9 10; do '$bin' $flg -w -c '$SQ' -o '$outo'; done" 2>/dev/null
    perf report -i /tmp/h4.perf --stdio --no-children --percent-limit 0.5 2>/dev/null | grep -E "^[[:space:]]*[0-9]+\.[0-9]+%" | head -n 28
    echo "--- PROFILE $nm (branch-misses:u, 10x loop) ---"
    taskset -c 2 perf record -e branch-misses:u -c 500 -o /tmp/h4.perf -- bash -c "for i in 1 2 3 4 5 6 7 8 9 10; do '$bin' $flg -w -c '$SQ' -o '$outo'; done" 2>/dev/null
    perf report -i /tmp/h4.perf --stdio --no-children --percent-limit 0.5 2>/dev/null | grep -E "^[[:space:]]*[0-9]+\.[0-9]+%" | head -n 22
  done
  rm -f /tmp/h4.perf /tmp/h4-prof-p.o /tmp/h4-prof-d.o /tmp/h4-prof-161.o
} | tee "$OUT/h4_perf_profile.txt"
echo "HOLD4C_DONE"
