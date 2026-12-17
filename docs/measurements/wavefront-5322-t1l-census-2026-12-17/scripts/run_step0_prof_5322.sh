#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/5322-agy"
BIN="$DIR/bin"
RES="$DIR/results"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"
STOCK_G="$BIN/buster-wf-cc-g"
WF="$BIN/buster-wf"
TMP="/dev/shm/wf_5322_prof_$$"

mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5322
  EXCLUSIVE_TITLE="Wavefront #5322 Step 0 9700X cycle split"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5322"
)

python3 "$DIR/make_zydis_stub_5322.py" "$DIR/raddbg_5320.tsv" "$RAD/src" "$TMP/stubs" >/dev/null

SQ_FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
SH_FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite")
RAD_COMMON=(-O0 -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_BIN_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_LNK_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")

# 1. Cold buster-wf-cc-g: perf stat -r 5 + flat perf record (cycles:u, instructions:u) on all 7 corpora + raddbg_no_zydis_20
run_cold_prof() {
  local name="$1"; local reps="$2"; shift 2
  local out="$RES/cold_prof_${name}.txt"
  echo "=== COLD PROF [$name, reps=$reps] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    CC_G="$1"; TMP="$2"; NAME="$3"; REPS="$4"; shift 4
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
    echo "--- perf stat -r 5 (single cold invocation) ---"
    taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,L1-dcache-load-misses:u -- \
      "$CC_G" "$@" -o "$TMP/cs_${NAME}.o" 2>&1
    PFILE="$TMP/perf_cold_${NAME}.data"
    taskset -c 2 perf record -q -o "$PFILE" -e cycles:u -c 50003 -- \
      bash -c "for i in \$(seq 1 $REPS); do \"\$@\"; done" _ "$CC_G" "$@" -o "$TMP/cp_${NAME}.o"
    echo "--- perf report cycles:u (top 60 symbols, total period across REPS=$REPS) ---"
    perf report -i "$PFILE" --stdio --no-children --percent-limit 0.02 --sort symbol --show-total-period 2>/dev/null | awk "NR<=80"
    rm -f "$PFILE"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$STOCK_G" "$TMP" "$name" "$reps" "$@" > "$out" 2>&1
  grep -E 'cycles:u|wf_intern_batch|wf_intern_l2|wf_intern_resolve|wf_t1_intern_24|wf_t1s_intern|wf_intern_t1s|wf_intern_block|wf_parse_ints|wf_intern_tile|wf_pp_intern' "$out" | awk "NR<=20" || true
}

run_cold_prof raddbg_base 15 -c -I"$TMP/stubs/raddbg_base" "${RAD_COMMON[@]}" "$TMP/stubs/raddbg_base/raddbg/raddbg_main.c"
run_cold_prof raddbg_no_zydis_20 15 -c -I"$TMP/stubs/raddbg_no_zydis_20" "${RAD_COMMON[@]}" "$TMP/stubs/raddbg_no_zydis_20/raddbg/raddbg_main.c"
run_cold_prof radbin 25 "${RAD_BIN_FLAGS[@]}" "$RAD/src/radbin/radbin_main.c"
run_cold_prof lnk 25 "${RAD_LNK_FLAGS[@]}" "$RAD/src/linker/lnk.c"
run_cold_prof sqlite3 30 "${SQ_FLAGS[@]}" "$CORP/sqlite/sqlite3.c"
run_cold_prof shell 40 "${SH_FLAGS[@]}" "$CORP/sqlite/shell.c"

echo "=== COLD PROF [lua33] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  CC_G="$1"; TMP="$2"; LIST="$3"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/lua_p2"
  cd "$TMP/lua_p2"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
  echo "--- perf stat -r 5 ---"
  taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,L1-dcache-load-misses:u -- \
    "$CC_G" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}" 2>&1
  PFILE="$TMP/perf_cold_lua33.data"
  taskset -c 2 perf record -q -o "$PFILE" -e cycles:u -c 50003 -- \
    bash -c "for i in \$(seq 1 20); do \"\$@\"; done" _ "$CC_G" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}"
  echo "--- perf report cycles:u (REPS=20) ---"
  perf report -i "$PFILE" --stdio --no-children --percent-limit 0.02 --sort symbol --show-total-period 2>/dev/null | awk "NR<=80"
  rm -f "$PFILE"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK_G" "$TMP" "$LUA_LIST" > "$RES/cold_prof_lua33.txt" 2>&1
grep -E 'cycles:u|wf_intern_batch|wf_intern_l2|wf_intern_resolve|wf_t1_intern_24|wf_intern_block' "$RES/cold_prof_lua33.txt" | awk "NR<=20" || true

echo "=== COLD PROF [musl1336] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  CC_G="$1"; TMP="$2"; LIST="$3"; CORP="$4"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/musl_p2"
  cd "$TMP/musl_p2"
  FLAGS=(-w -std=c99 -D_XOPEN_SOURCE=700
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
    -I"$CORP/libc/musl/include")
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
  echo "--- perf stat -r 5 ---"
  taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,L1-dcache-load-misses:u -- \
    "$CC_G" "${FLAGS[@]}" -c "${FILES[@]}" 2>&1
  PFILE="$TMP/perf_cold_musl1336.data"
  taskset -c 2 perf record -q -o "$PFILE" -e cycles:u -c 50003 -- \
    bash -c "for i in \$(seq 1 10); do \"\$@\"; done" _ "$CC_G" "${FLAGS[@]}" -c "${FILES[@]}"
  echo "--- perf report cycles:u (REPS=10) ---"
  perf report -i "$PFILE" --stdio --no-children --percent-limit 0.02 --sort symbol --show-total-period 2>/dev/null | awk "NR<=80"
  rm -f "$PFILE"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK_G" "$TMP" "$MUSL_LIST" "$CORP" > "$RES/cold_prof_musl1336.txt" 2>&1
grep -E 'cycles:u|wf_intern_batch|wf_intern_l2|wf_intern_resolve|wf_t1_intern_24|wf_intern_block' "$RES/cold_prof_musl1336.txt" | awk "NR<=20" || true

# 2. Warm buster-wf --bench-warm 15 (cycles:u + dwarf callgraph for wf_intern_l2 caller attribution + IBS retired ops) on raddbg_base & raddbg_no_zydis_20!
for v in raddbg_base raddbg_no_zydis_20; do
  echo "=== WARM WF PROF [$v] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    WF="$1"; TMP="$2"; V="$3"; shift 3
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    PFILE="$TMP/perf_wf_${V}.data"
    taskset -c 2 perf record -q -o "$PFILE" -e cycles:u -c 50003 -- \
      "$WF" --bench-warm 15 "$TMP/stubs/$V/raddbg/raddbg_main.c" "$TMP/wf_${V}.o" -I"$TMP/stubs/$V" "$@"
    echo "--- perf report cycles:u (warm buster-wf, 15+1 reps) ---"
    perf report -i "$PFILE" --stdio --no-children --percent-limit 0.02 --sort symbol --show-total-period 2>/dev/null | awk "NR<=80"
    rm -f "$PFILE"

    PFILE2="$TMP/perf_wfcg_${V}.data"
    taskset -c 2 perf record -q -o "$PFILE2" -e cycles:u --call-graph dwarf,4096 -c 100003 -- \
      "$WF" --bench-warm 10 "$TMP/stubs/$V/raddbg/raddbg_main.c" "$TMP/wf_${V}.o" -I"$TMP/stubs/$V" "$@"
    echo "--- wf_intern_l2 caller attribution (dwarf) ---"
    perf report -i "$PFILE2" --stdio --children -g fractal,0.02,caller --percent-limit 0.02 --sort symbol 2>/dev/null \
      | awk "/wf_intern_l2|wf_intern_batch_t1l|wf_pp_intern_baked_zmm56/{c=12} c>0{print; c--}" | awk "NR<=80"
    rm -f "$PFILE2"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WF" "$TMP" "$v" "${RAD_COMMON[@]}" > "$RES/warm_wf_prof_${v}.txt" 2>&1
  grep -E 'wf_intern_batch|wf_intern_l2|wf_intern_resolve|wf_t1_intern_24|wf_intern_block|wf_parse_ints' "$RES/warm_wf_prof_${v}.txt" | awk "NR<=20" || true
done

# 3. Also check IBS zero-skid ops AND cold dwarf callgraph for wf_intern_l2 on raddbg_base & raddbg_no_zydis_20!
for v in raddbg_base raddbg_no_zydis_20; do
  echo "=== IBS & COLD CALLGRAPH [$v] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    CC_G="$1"; TMP="$2"; V="$3"; shift 3
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    PFILE="$TMP/perf_ibs_${V}.data"
    taskset -c 2 perf record -q -o "$PFILE" -e ibs_op/cnt_ctl=1/ -c 20011 -- \
      bash -c "for i in \$(seq 1 10); do \"\$@\"; done" _ "$CC_G" -c -I"$TMP/stubs/$V" "$@" "$TMP/stubs/$V/raddbg/raddbg_main.c" -o "$TMP/ibs_${V}.o"
    echo "--- perf report ibs_op/cnt_ctl=1/ (zero-skid retired ops, 10 cold runs) ---"
    perf report -i "$PFILE" --stdio --no-children --percent-limit 0.02 --sort symbol --show-total-period 2>/dev/null | awk "NR<=80"
    rm -f "$PFILE"

    PFILE2="$TMP/perf_ccg_${V}.data"
    taskset -c 2 perf record -q -o "$PFILE2" -e cycles:u --call-graph dwarf,4096 -c 100003 -- \
      bash -c "for i in \$(seq 1 10); do \"\$@\"; done" _ "$CC_G" -c -I"$TMP/stubs/$V" "$@" "$TMP/stubs/$V/raddbg/raddbg_main.c" -o "$TMP/ccg_${V}.o"
    echo "--- cold buster-wf-cc-g wf_intern_l2 callers (dwarf) ---"
    perf report -i "$PFILE2" --stdio --children -g fractal,0.02,caller --percent-limit 0.02 --sort symbol 2>/dev/null \
      | awk "/wf_intern_l2|wf_intern_batch_t1l|wf_pp_intern_baked_zmm56/{c=12} c>0{print; c--}" | awk "NR<=80"
    rm -f "$PFILE2"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$STOCK_G" "$TMP" "$v" "${RAD_COMMON[@]}" > "$RES/ibs_cg_${v}.txt" 2>&1
  grep -E 'wf_intern_batch|wf_intern_l2|wf_intern_resolve|wf_t1_intern_24|wf_intern_block' "$RES/ibs_cg_${v}.txt" | awk "NR<=15" || true
done

echo "=== STEP 0 PROF COMPLETE ==="
