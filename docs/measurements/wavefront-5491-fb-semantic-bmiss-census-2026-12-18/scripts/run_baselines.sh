#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/census-5491-fb-semantic-bmiss"
BIN="$WORK/bin"
RAW="$WORK/raw/baselines"
mkdir -p "$RAW"

CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
mapfile -t LUA_FILES < "$WORK/corpora/lua33.list"
mapfile -t MUSL_FILES < "$WORK/corpora/musl1336.list"

RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
RADF_WF=(-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)

TMP="/dev/shm/c5491_base_$$"
mkdir -p "$TMP/lua" "$TMP/musl"
trap 'rm -rf "$TMP"' EXIT

{
  echo "=== PRE-RUN LOAD $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "$RAW/load.txt"

run_corpus() {
  local name="$1"
  local rundir="$2"
  local reps="$3"
  shift 3
  local cmdf="$TMP/cmd_${name}.txt"
  { echo "@dir=$rundir"; echo "$BIN/buster-wf-cc-g"; printf '%s\n' "$@"; } > "$cmdf"
  # Warmup
  (cd "$rundir" && taskset -c 2 "$BIN/buster-wf-cc-g" "$@")
  # Wall median
  taskset -c 15 "$BIN/parrun" "$reps" 2 "$cmdf" > "$RAW/${name}_wall.txt"
  # Pass A: 4 HW events (cycles:u, cycles:k, instructions:u, branch-misses:u) + minor-faults SW
  (cd "$rundir" && taskset -c 2 perf stat -j -r "$reps" -e cycles:u,cycles:k,instructions:u,branch-misses:u,minor-faults -o "$RAW/${name}_passA.json" -- "$BIN/buster-wf-cc-g" "$@")
  # Pass B: 4 HW events (branches:u, L1-icache-load-misses:u, FE_NOOP=r1000001a0:u, BE_STAL=r100001ea0:u)
  (cd "$rundir" && taskset -c 2 perf stat -j -r "$reps" -e branches:u,L1-icache-load-misses:u,r1000001a0:u,r100001ea0:u -o "$RAW/${name}_passB.json" -- "$BIN/buster-wf-cc-g" "$@")
  # Pass C: 4 HW events (ic_cache_fill_l2:u, op_cache_hit_miss.op_cache_miss:u, L1-dcache-load-misses:u, ex_ret_cond:u)
  (cd "$rundir" && taskset -c 2 perf stat -j -r "$reps" -e ic_cache_fill_l2:u,op_cache_hit_miss.op_cache_miss:u,L1-dcache-load-misses:u,ex_ret_cond:u -o "$RAW/${name}_passC.json" -- "$BIN/buster-wf-cc-g" "$@")
}

run_corpus sqlite3  "$TMP"      11 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq.o"
run_corpus raddbg   "$TMP"       7 "${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/rad.o"
run_corpus lnk      "$TMP"       9 "${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/lnk.o"
run_corpus lua33    "$TMP/lua"  11 "${LUAF[@]}" "${LUA_FILES[@]}"
run_corpus musl1336 "$TMP/musl"  7 "${MUSLF[@]}" "${MUSL_FILES[@]}"

# Warm --perf-stages 5 on single-TU corpora (sqlite3, raddbg, lnk)
{
  echo "=== sqlite3 ==="
  taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$CORP/sqlite/sqlite3.c" "$TMP/sq_wf.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
  echo "=== raddbg ==="
  taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$RAD/src/raddbg/raddbg_main.c" "$TMP/rad_wf.o" "${RADF_WF[@]}"
  echo "=== lnk ==="
  taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$RAD/src/linker/lnk.c" "$TMP/lnk_wf.o" "${RADF_WF[@]}"
} > "$RAW/perf_stages_3tu.txt" 2>&1

# Verify 100.00% running share across EVERY JSON file
python3 - <<'PY'
import glob, json, os, sys
raw = os.path.expanduser("~/buster-fast-bench/census-5491-fb-semantic-bmiss/raw/baselines")
bad = 0
cnt = 0
for p in sorted(glob.glob(f"{raw}/*_pass*.json")):
    with open(p) as f:
        for line in f:
            line = line.strip()
            if not line: continue
            obj = json.loads(line)
            if "pcnt-running" in obj:
                cnt += 1
                if float(obj["pcnt-running"]) != 100.0:
                    print(f"MUX_FAIL {os.path.basename(p)}: {obj}", file=sys.stderr)
                    bad += 1
print(f"JSON_RUNNING_SHARE_CHECK: checked={cnt} bad={bad}")
if bad: sys.exit(1)
PY

{
  echo "=== POST-RUN LOAD $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$RAW/load.txt"
echo "BASELINES_DONE"
