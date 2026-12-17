#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/0c-censuses-agy"
BIN="$DIR/bin"
RES="$DIR/results/4b"
TMP="/dev/shm/wf_0c_4b_$$"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"

mkdir -p "$RES" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-0c-censuses
  EXCLUSIVE_TITLE="Wavefront 0C Sub-Census 4B (#5215+#5220 2x2 T1M runtime control)"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5215"
)

STOCK="$BIN/buster-wf-cc"
STATS_BIN="$BIN/buster-wf-cc-4b-stats"
WF4B="$BIN/buster-wf-4b"
BENCH="$BIN/wf_bench"

SQ_FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
RAD_DBG_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_BIN_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_LNK_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")

# 1. Bit-identity + exact accounting across all 4 corpora in ONE <1s exclusive hold
echo "=== 4B BIT-ID + STATS [all 4 corpora] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  STOCK="$1"; P0="$2"; STATS="$3"; TMP="$4"; RES="$5"; CORP="$6"; RAD="$7"; HDR="$8"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
  run_one() {
    local NAME="$1"; shift
    {
      local ok=0
      for try in 1 2; do
        rm -f "$TMP/${NAME}_stock.o" "$TMP/${NAME}_a"*.o "$TMP/${NAME}_s"*.o
        taskset -c 2 "$STOCK" "$@" -o "$TMP/${NAME}_stock.o"
        local all_eq=1
        for arm in "16:0" "15:0" "16:1" "15:1"; do
          local sh="${arm%:*}"; local dd="${arm#*:}"
          taskset -c 2 "$P0" --t1m-unity-shift "$sh" --t1m-dedup "$dd" "$@" -o "$TMP/${NAME}_a_${sh}_${dd}.o"
          if ! cmp -s "$TMP/${NAME}_stock.o" "$TMP/${NAME}_a_${sh}_${dd}.o"; then all_eq=0; fi
          echo -n "ARM=${NAME}_sh${sh}_dd${dd} "
          taskset -c 2 "$STATS" --t1m-unity-shift "$sh" --t1m-dedup "$dd" "$@" -o "$TMP/${NAME}_s_${sh}_${dd}.o" 2>&1
          if ! cmp -s "$TMP/${NAME}_stock.o" "$TMP/${NAME}_s_${sh}_${dd}.o"; then all_eq=0; fi
        done
        if [ "$all_eq" = 1 ]; then ok=1; break; fi
        echo "[retry $try] $NAME differed"
      done
      [ "$ok" = 1 ] || { echo "BIT_ID FAIL: $NAME" >&2; exit 1; }
      echo "BIT_ID OK ALL 4 ARMS: $NAME ($(stat -c%s "$TMP/${NAME}_stock.o") B, sha256=$(sha256sum "$TMP/${NAME}_stock.o" | awk "{print \$1}"))"
    } | tee "$RES/stats_${NAME}.txt"
  }
  run_one raddbg  -O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL="\"raddbg\""  -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/raddbg/raddbg_main.c"
  run_one radbin  -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL="\"radbin\""  -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/radbin/radbin_main.c"
  run_one lnk     -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL="\"radlink\"" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/linker/lnk.c"
  run_one sqlite3 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK" "$BIN/buster-wf-cc-4b-p0" "$STATS_BIN" "$TMP" "$RES" "$CORP" "$RAD" "$HDR"

# 2. --perf-stages (all arms per corpus in 1 short ~2-6s exclusive hold per corpus)
run_ps_corpus() {
  local name="$1"; local is_unity="$2"; local src="$3"; shift 3
  local arms_str="16:0 15:0 16:1 15:1"
  local uflag=()
  if [ "$is_unity" = 1 ]; then
    uflag=(--unity)
  else
    arms_str="16:0 16:1"
  fi
  echo "=== 4B PERF-STAGES [$name unity=$is_unity] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    WF4B="$1"; TMP="$2"; RES="$3"; NAME="$4"; ARMS_STR="$5"; SRC="$6"; shift 6
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
    for arm in $ARMS_STR; do
      sh="${arm%:*}"; dd="${arm#*:}"
      taskset -c 2 "$WF4B" --perf-stages 5 "$SRC" "$TMP/ps_${NAME}_${sh}_${dd}.o" --t1m-unity-shift "$sh" --t1m-dedup "$dd" "$@" \
        > "$RES/ps_${NAME}_sh${sh}_dd${dd}.txt" 2>&1
      echo "--- ps_${NAME}_sh${sh}_dd${dd} ---"
      grep -E "^(uninstrumented_ref:|INTERN |SUM_STAGES )" "$RES/ps_${NAME}_sh${sh}_dd${dd}.txt" || true
    done
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WF4B" "$TMP" "$RES" "$name" "$arms_str" "$src" "${uflag[@]}" "$@"
}

run_ps_corpus raddbg  1 "$RAD/src/raddbg/raddbg_main.c" -O0 -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"'  -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system"
run_ps_corpus radbin  1 "$RAD/src/radbin/radbin_main.c" -O0 -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"'  -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system"
run_ps_corpus lnk     1 "$RAD/src/linker/lnk.c"         -O0 -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system"
run_ps_corpus sqlite3 0 "$CORP/sqlite/sqlite3.c"        -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION

# 3. Cold perf stat (1 short ~3-6s hold per corpus)
run_pstat_one() {
  local name="$1"; local is_unity="$2"; shift 2
  local arms=("16:0" "15:0" "16:1" "15:1")
  if [ "$is_unity" = 0 ]; then arms=("16:0" "16:1"); fi
  echo "=== 4B COLD PERF STAT [$name] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    P0="$1"; TMP="$2"; NAME="$3"; ARMS_STR="$4"; shift 4
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
    for arm in $ARMS_STR; do
      sh="${arm%:*}"; dd="${arm#*:}"
      echo "--- ARM ${NAME} sh=${sh} dd=${dd} (pass A: core + faults) ---"
      taskset -c 2 perf stat -r 10 -e cycles:u,cycles:k,instructions:u,minor-faults,dTLB-load-misses:u -- \
        "$P0" --t1m-unity-shift "$sh" --t1m-dedup "$dd" "$@" -o "$TMP/pf_${NAME}_${sh}_${dd}.o" 2>&1
      echo "--- ARM ${NAME} sh=${sh} dd=${dd} (pass B: L2D + SWPF MAB) ---"
      taskset -c 2 perf stat -r 10 -e r00f864:u,r000864:u,r000152:u,r000252:u -- \
        "$P0" --t1m-unity-shift "$sh" --t1m-dedup "$dd" "$@" -o "$TMP/pf_${NAME}_${sh}_${dd}.o" 2>&1
    done
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$BIN/buster-wf-cc-4b-p0" "$TMP" "$name" "${arms[*]}" "$@" > "$RES/pstat_${name}.txt" 2>&1
  echo "[done pstat $name]"
}

run_pstat_one raddbg  1 "${RAD_DBG_FLAGS[@]}" "$RAD/src/raddbg/raddbg_main.c"
run_pstat_one radbin  1 "${RAD_BIN_FLAGS[@]}" "$RAD/src/radbin/radbin_main.c"
run_pstat_one lnk     1 "${RAD_LNK_FLAGS[@]}" "$RAD/src/linker/lnk.c"
run_pstat_one sqlite3 0 "${SQ_FLAGS[@]}" "$CORP/sqlite/sqlite3.c"

# 4. 2x2 wf_bench --pair (after-itself #5266) across ALL 3 intra-page placements (0, +1088B, +2112B), 1 hold per corpus (~10-28s each!)
run_pair_corpus() {
  local name="$1"; local is_unity="$2"; local src_bytes="$3"; local reps="$4"; shift 4
  echo "=== 4B PAIR [$name 3-placements reps=$reps] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
    set -euo pipefail
    BENCH="$1"; BIN="$2"; TMP="$3"; RES="$4"; NAME="$5"; IS_U="$6"; BYTES="$7"; REPS="$8"; shift 8
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
    for pad in 0 1040 2096; do
      B="$BIN/buster-wf-cc-4b-p${pad}"
      if [ "$IS_U" = 1 ]; then
        "$BENCH" --cpu 2 --reps "$REPS" --repeat 2 --bytes "$BYTES" --raw "$RES/pair_${NAME}_p${pad}.raw" --pair -- \
          m4_off "$B" --t1m-unity-shift 16 --t1m-dedup 0 "$@" -o "$TMP/p_${NAME}_a.o" ::: \
          m2_off "$B" --t1m-unity-shift 15 --t1m-dedup 0 "$@" -o "$TMP/p_${NAME}_b.o" ::: \
          m4_on  "$B" --t1m-unity-shift 16 --t1m-dedup 1 "$@" -o "$TMP/p_${NAME}_c.o" ::: \
          m2_on  "$B" --t1m-unity-shift 15 --t1m-dedup 1 "$@" -o "$TMP/p_${NAME}_d.o" \
          > "$RES/pair_${NAME}_p${pad}.txt" 2>&1
      else
        "$BENCH" --cpu 2 --reps "$REPS" --repeat 2 --bytes "$BYTES" --raw "$RES/pair_${NAME}_p${pad}.raw" --pair -- \
          sq_off "$B" --t1m-unity-shift 16 --t1m-dedup 0 "$@" -o "$TMP/p_${NAME}_a.o" ::: \
          sq_on  "$B" --t1m-unity-shift 16 --t1m-dedup 1 "$@" -o "$TMP/p_${NAME}_b.o" \
          > "$RES/pair_${NAME}_p${pad}.txt" 2>&1
      fi
      echo "--- pair_${NAME}_p${pad} ---"
      grep -E "after itself|after other|pair \|" "$RES/pair_${NAME}_p${pad}.txt" || true
    done
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$BENCH" "$BIN" "$TMP" "$RES" "$name" "$is_unity" "$src_bytes" "$reps" "$@"
}

run_pair_corpus raddbg  1 0       15 "${RAD_DBG_FLAGS[@]}" "$RAD/src/raddbg/raddbg_main.c"
run_pair_corpus radbin  1 0       21 "${RAD_BIN_FLAGS[@]}" "$RAD/src/radbin/radbin_main.c"
run_pair_corpus lnk     1 0       21 "${RAD_LNK_FLAGS[@]}" "$RAD/src/linker/lnk.c"
run_pair_corpus sqlite3 0 9507037 21 "${SQ_FLAGS[@]}"      "$CORP/sqlite/sqlite3.c"

echo "=== 4B_ALL_DONE ==="
