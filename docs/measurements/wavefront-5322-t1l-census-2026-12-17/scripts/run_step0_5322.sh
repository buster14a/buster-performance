#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/5322-agy"
CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang | head -n 1)"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"
RES="$DIR/results"
BIN="$DIR/bin"
TMP="/dev/shm/wf_5322_step0_$$"

mkdir -p "$RES" "$BIN" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5322
  EXCLUSIVE_TITLE="Wavefront #5322 Step 0 T1L census"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5322"
)

# 1. Apply probe and build binaries under one exclusive lock
python3 "$DIR/apply_probe_5322.py" "$DIR"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  CLANG="$1"; DIR="$2"; BIN="$3"
  echo "[build] clang=$($CLANG --version | head -n 1)"
  "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -I"$DIR/repo/src" "$DIR/repo/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf" -lm
  "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    -I"$DIR/repo/src" "$DIR/repo/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc"
  "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    -I"$DIR/repo/src" "$DIR/repo/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc-g"
  "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -DBUSTER_WF_CENSUS_5322 \
    -I"$DIR/probe_repo/src" "$DIR/probe_repo/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-census5322"
  "$CLANG" -O2 -Wall -Wextra -Werror "$DIR/repo/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm
  sha256sum "$BIN/buster-wf" "$BIN/buster-wf-cc" "$BIN/buster-wf-cc-g" "$BIN/buster-wf-census5322" "$BIN/wf_bench"
  echo "=== intern symbols in buster-wf-cc-g ==="
  nm -S "$BIN/buster-wf-cc-g" | grep -E "wf_intern|wf_t1|wf_pp_intern|wf_parse_ints" | sort
' _ "$CLANG" "$DIR" "$BIN" | tee "$RES/build.log"

STOCK="$BIN/buster-wf-cc"
STOCK_G="$BIN/buster-wf-cc-g"
PROBE="$BIN/buster-wf-census5322"
WF="$BIN/buster-wf"

# 2. Run 7-corpus census + 100% SHA-256 bit-identity verification (1 lock per corpus)
rm -f "$RES/census_run.log"
run_one_single() {
  local name="$1"; shift
  local out_tsv="$RES/census_${name}.tsv"
  rm -f "$out_tsv"
  echo "=== CENSUS [$name] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    STOCK="$1"; PROBE="$2"; TMP="$3"; NAME="$4"; OUT="$5"; shift 5
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    ok=0
    for try in 1 2; do
      rm -f "$OUT" "$TMP/${NAME}_s.o" "$TMP/${NAME}_p.o"
      "$STOCK" "$@" -o "$TMP/${NAME}_s.o"
      BUSTER_WF_CENSUS_5322_OUT="$OUT" "$PROBE" "$@" -o "$TMP/${NAME}_p.o"
      if cmp -s "$TMP/${NAME}_s.o" "$TMP/${NAME}_p.o"; then
        ok=1
        break
      fi
      echo "[retry $try] $NAME differed (possible __TIME__ tick)"
    done
    if [ "$ok" != 1 ]; then
      echo "BIT_ID FAIL: $NAME" >&2
      exit 1
    fi
    echo "BIT_ID OK: $NAME ($(stat -c%s "$TMP/${NAME}_s.o") B, sha256=$(sha256sum "$TMP/${NAME}_s.o" | awk "{print \$1}"))"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$STOCK" "$PROBE" "$TMP" "$name" "$out_tsv" "$@"
}

SQ_FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
SH_FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite")
RAD_DBG_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_BIN_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_LNK_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")

run_one_single sqlite3 "${SQ_FLAGS[@]}" "$CORP/sqlite/sqlite3.c" | tee -a "$RES/census_run.log"
run_one_single shell "${SH_FLAGS[@]}" "$CORP/sqlite/shell.c" | tee -a "$RES/census_run.log"
run_one_single raddbg "${RAD_DBG_FLAGS[@]}" "$RAD/src/raddbg/raddbg_main.c" | tee -a "$RES/census_run.log"
run_one_single radbin "${RAD_BIN_FLAGS[@]}" "$RAD/src/radbin/radbin_main.c" | tee -a "$RES/census_run.log"
run_one_single lnk "${RAD_LNK_FLAGS[@]}" "$RAD/src/linker/lnk.c" | tee -a "$RES/census_run.log"

# Lua 33 (default production batch with preamble pool, bit-identical to stock!)
echo "=== CENSUS [lua33] ===" | tee -a "$RES/census_run.log"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  STOCK="$1"; PROBE="$2"; TMP="$3"; OUT="$4"; LIST="$5"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/lua_s" "$TMP/lua_p"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  (cd "$TMP/lua_s" && "$STOCK" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}")
  (cd "$TMP/lua_p" && BUSTER_WF_CENSUS_5322_OUT="$OUT" "$PROBE" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}")
  diff -rq "$TMP/lua_s" "$TMP/lua_p"
  echo "BIT_ID OK: lua33 (${#FILES[@]} units)"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK" "$PROBE" "$TMP" "$RES/census_lua33.tsv" "$LUA_LIST" | tee -a "$RES/census_run.log"

# musl 1,336 (default production batch with preamble pool, bit-identical to stock!)
echo "=== CENSUS [musl1336] ===" | tee -a "$RES/census_run.log"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  STOCK="$1"; PROBE="$2"; TMP="$3"; OUT="$4"; LIST="$5"; CORP="$6"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/musl_s" "$TMP/musl_p"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  FLAGS=(-w -std=c99 -D_XOPEN_SOURCE=700
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
    -I"$CORP/libc/musl/include")
  (cd "$TMP/musl_s" && "$STOCK" "${FLAGS[@]}" -c "${FILES[@]}")
  (cd "$TMP/musl_p" && BUSTER_WF_CENSUS_5322_OUT="$OUT" "$PROBE" "${FLAGS[@]}" -c "${FILES[@]}")
  diff -rq "$TMP/musl_s" "$TMP/musl_p"
  echo "BIT_ID OK: musl1336 (${#FILES[@]} units)"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK" "$PROBE" "$TMP" "$RES/census_musl1336.tsv" "$MUSL_LIST" "$CORP" | tee -a "$RES/census_run.log"

# 3. Zydis 20-table stub census (exact lookup/miss/conflict/repeat delta for #5320's +7.94M INTERN pool!)
python3 "$DIR/make_zydis_stub_5322.py" "$DIR/raddbg_5320.tsv" "$RAD/src" "$TMP/stubs" | tee "$RES/zydis_stub_gen.log"

RAD_COMMON=(-O0 -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")

for v in raddbg_base raddbg_no_zydis_flat19 raddbg_no_zydis_opdefs raddbg_no_zydis_20; do
  echo "=== ZYDIS CENSUS [$v] ===" | tee -a "$RES/census_run.log"
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    PROBE="$1"; TMP="$2"; V="$3"; OUT="$4"; shift 4
    BUSTER_WF_CENSUS_5322_OUT="$OUT" "$PROBE" -c -I"$TMP/stubs/$V" "$@" "$TMP/stubs/$V/raddbg/raddbg_main.c" -o "$TMP/${V}.o"
  ' _ "$PROBE" "$TMP" "$v" "$RES/census_${v}.tsv" "${RAD_COMMON[@]}"
done

# 4. --perf-stages 5 on raddbg_base vs raddbg_no_zydis_20, plus radbin/lnk/sqlite3/shell
run_ps() {
  local name="$1"; local src="$2"; shift 2
  local out="$RES/ps_${name}.txt"
  echo "=== PERF-STAGES [$name] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    WF="$1"; TMP="$2"; NAME="$3"; SRC="$4"; shift 4
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    taskset -c 2 "$WF" --perf-stages 5 "$SRC" "$TMP/ps_${NAME}.o" "$@"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WF" "$TMP" "$name" "$src" "$@" > "$out" 2>&1
  grep -E '^(uninstrumented_ref:|INTERN |SUM_STAGES )' "$out"
}

run_ps raddbg_base "$TMP/stubs/raddbg_base/raddbg/raddbg_main.c" -I"$TMP/stubs/raddbg_base" "${RAD_COMMON[@]}"
run_ps raddbg_no_zydis_20 "$TMP/stubs/raddbg_no_zydis_20/raddbg/raddbg_main.c" -I"$TMP/stubs/raddbg_no_zydis_20" "${RAD_COMMON[@]}"
run_ps radbin "$RAD/src/radbin/radbin_main.c" -O0 -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system"
run_ps lnk "$RAD/src/linker/lnk.c" -O0 -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system"
run_ps sqlite3 "$CORP/sqlite/sqlite3.c" -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
run_ps shell "$CORP/sqlite/shell.c" -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite"

# 5. Production cold buster-wf-cc-g hardware perf stat + perf record (cycles:u + LBR callgraph) on all 7 corpora + raddbg_no_zydis_20!
run_cold_prof() {
  local name="$1"; local reps="$2"; shift 2
  local out="$RES/cold_prof_${name}.txt"
  echo "=== COLD PROF [$name, reps=$reps] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    CC_G="$1"; TMP="$2"; NAME="$3"; REPS="$4"; shift 4
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    echo "--- perf stat -r 5 (single cold invocation) ---"
    taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,L1-dcache-load-misses:u -- \
      "$CC_G" "$@" -o "$TMP/cs_${NAME}.o" 2>&1
    PFILE="$TMP/perf_cold_${NAME}.data"
    taskset -c 2 perf record -q -o "$PFILE" -e cycles:u --call-graph lbr -c 50003 -- \
      bash -c "for i in \$(seq 1 $REPS); do \"\$@\"; done" _ "$CC_G" "$@" -o "$TMP/cp_${NAME}.o"
    echo "--- perf report --stdio --no-children (top 50 symbols, cycles:u) ---"
    perf report -i "$PFILE" --stdio --no-children --percent-limit 0.05 --sort symbol --show-total-period 2>/dev/null | head -n 75
    echo "--- perf report --stdio --children (wf_intern* callers) ---"
    perf report -i "$PFILE" --stdio --children -g fractal,0.05,caller --percent-limit 0.05 --sort symbol 2>/dev/null \
      | grep -A 8 -E "wf_intern_l2|wf_intern_batch_t1l|wf_intern_batch_t1_2w|wf_intern_batch_t1s_4w|wf_intern_resolve_t1_mask_cold|wf_t1_intern_24_entry_cold|wf_pp_intern_baked" | head -n 140 || true
    rm -f "$PFILE"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$STOCK_G" "$TMP" "$name" "$reps" "$@" > "$out" 2>&1
  grep -E 'cycles:u|wf_intern_batch|wf_intern_l2|wf_intern_resolve|wf_t1_intern_24|wf_intern_block' "$out" | head -n 15 || true
}

run_cold_prof raddbg_base 15 -c -I"$TMP/stubs/raddbg_base" "${RAD_COMMON[@]}" "$TMP/stubs/raddbg_base/raddbg/raddbg_main.c"
run_cold_prof raddbg_no_zydis_20 15 -c -I"$TMP/stubs/raddbg_no_zydis_20" "${RAD_COMMON[@]}" "$TMP/stubs/raddbg_no_zydis_20/raddbg/raddbg_main.c"
run_cold_prof radbin 25 "${RAD_BIN_FLAGS[@]}" "$RAD/src/radbin/radbin_main.c"
run_cold_prof lnk 25 "${RAD_LNK_FLAGS[@]}" "$RAD/src/linker/lnk.c"
run_cold_prof sqlite3 30 "${SQ_FLAGS[@]}" "$CORP/sqlite/sqlite3.c"
run_cold_prof shell 40 "${SH_FLAGS[@]}" "$CORP/sqlite/shell.c"

# Cold prof for Lua 33 and musl 1,336
echo "=== COLD PROF [lua33] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  CC_G="$1"; TMP="$2"; LIST="$3"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/lua_p2"
  cd "$TMP/lua_p2"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  echo "--- perf stat -r 5 ---"
  taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,L1-dcache-load-misses:u -- \
    "$CC_G" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}" 2>&1
  PFILE="$TMP/perf_cold_lua33.data"
  taskset -c 2 perf record -q -o "$PFILE" -e cycles:u --call-graph lbr -c 50003 -- \
    bash -c "for i in \$(seq 1 20); do \"\$@\"; done" _ "$CC_G" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}"
  echo "--- perf report --stdio --no-children ---"
  perf report -i "$PFILE" --stdio --no-children --percent-limit 0.05 --sort symbol --show-total-period 2>/dev/null | head -n 75
  rm -f "$PFILE"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK_G" "$TMP" "$LUA_LIST" > "$RES/cold_prof_lua33.txt" 2>&1
grep -E 'cycles:u|wf_intern_batch|wf_intern_l2|wf_intern_resolve|wf_t1_intern_24|wf_intern_block' "$RES/cold_prof_lua33.txt" | head -n 15 || true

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
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  echo "--- perf stat -r 5 ---"
  taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,L1-dcache-load-misses:u -- \
    "$CC_G" "${FLAGS[@]}" -c "${FILES[@]}" 2>&1
  PFILE="$TMP/perf_cold_musl1336.data"
  taskset -c 2 perf record -q -o "$PFILE" -e cycles:u --call-graph lbr -c 50003 -- \
    bash -c "for i in \$(seq 1 10); do \"\$@\"; done" _ "$CC_G" "${FLAGS[@]}" -c "${FILES[@]}"
  echo "--- perf report --stdio --no-children ---"
  perf report -i "$PFILE" --stdio --no-children --percent-limit 0.05 --sort symbol --show-total-period 2>/dev/null | head -n 75
  rm -f "$PFILE"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK_G" "$TMP" "$MUSL_LIST" "$CORP" > "$RES/cold_prof_musl1336.txt" 2>&1
grep -E 'cycles:u|wf_intern_batch|wf_intern_l2|wf_intern_resolve|wf_t1_intern_24|wf_intern_block' "$RES/cold_prof_musl1336.txt" | head -n 15 || true

# 6. Also run warm buster-wf perf record on raddbg_base & raddbg_no_zydis_20 to reconcile directly with #5320's --perf-stages!
for v in raddbg_base raddbg_no_zydis_20; do
  echo "=== WARM WF PROF [$v] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    WF="$1"; TMP="$2"; V="$3"; shift 3
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    PFILE="$TMP/perf_wf_${V}.data"
    taskset -c 2 perf record -q -o "$PFILE" -e cycles:u --call-graph lbr -c 50003 -- \
      "$WF" --bench-warm 15 "$TMP/stubs/$V/raddbg/raddbg_main.c" "$TMP/wf_${V}.o" -I"$TMP/stubs/$V" "$@"
    echo "--- perf report --stdio --no-children (top 40) ---"
    perf report -i "$PFILE" --stdio --no-children --percent-limit 0.05 --sort symbol --show-total-period 2>/dev/null | head -n 65
    echo "--- perf report --stdio --children (wf_intern_l2 callers) ---"
    perf report -i "$PFILE" --stdio --children -g fractal,0.05,caller --percent-limit 0.05 --sort symbol 2>/dev/null \
      | grep -A 8 -E "wf_intern_l2|wf_intern_batch_t1l|wf_intern_batch_t1_2w|wf_intern_batch_t1s_4w|wf_intern_resolve_t1_mask_cold|wf_t1_intern_24_entry_cold" | head -n 100 || true
    rm -f "$PFILE"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WF" "$TMP" "$v" "${RAD_COMMON[@]}" > "$RES/warm_wf_prof_${v}.txt" 2>&1
  grep -E 'wf_intern_batch|wf_intern_l2|wf_intern_resolve|wf_t1_intern_24|wf_intern_block' "$RES/warm_wf_prof_${v}.txt" | head -n 12 || true
done

echo "=== STEP 0 5322 COMPLETE ==="
