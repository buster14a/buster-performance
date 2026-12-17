#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/5320-agy"
WF="$DIR/bin/buster-wf"
CC="$DIR/bin/buster-wf-cc"
WB="$DIR/bin/wf_bench"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
MUSL_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"
RES="$DIR/results/cycle_attr"
TMP=/dev/shm/wf_5320_stub_$$

mkdir -p "$RES" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5320
  EXCLUSIVE_TITLE="Wavefront #5320 Step 0 cycle attribution"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5320"
)

echo "=== Generating stubbed variants in $TMP ==="
python3 "$DIR/make_stub_5320.py" \
  "$DIR/results" \
  "$TMP" \
  "$RAD/src" \
  "$CORP/sqlite/sqlite3.c" \
  "$CORP/sqlite/shell.c" \
  "$CORP/libc/musl" | tee "$RES/stub_gen.log"

run_ps() {
  local name="$1"; local src="$2"; shift 2
  local out="$RES/ps_${name}.txt"
  echo "=== PERF-STAGES [$name] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    WF="$1"; TMP="$2"; NAME="$3"; SRC="$4"; shift 4
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    taskset -c 2 "$WF" --perf-stages 5 "$SRC" "$TMP/${NAME}.o" "$@"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WF" "$TMP" "$name" "$src" "$@" > "$out" 2>&1
  grep -E '^(uninstrumented_ref:|LEX |INTERN |PP |STRUCT |FILE_SCOPE |FUNC_BODY |ENCODE |ELF_WRITE |SUM_STAGES )' "$out"
}

run_cold() {
  local name="$1"; shift
  local out="$RES/cold_${name}.txt"
  echo "=== COLD [$name] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    WB="$1"; shift
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    "$WB" "$@"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WB" "$@" > "$out" 2>&1
  grep '^run ' "$out"
}

# --- 1. sqlite3 ---
SQ_FLAGS=(-O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
run_ps sqlite3_base "$TMP/sqlite3_base.c" "${SQ_FLAGS[@]}"
run_ps sqlite3_no_tierA "$TMP/sqlite3_no_tierA.c" "${SQ_FLAGS[@]}"
run_cold sqlite3_base --cpu 2 --reps 7 --perf-reps 5 -- "$CC" "${SQ_FLAGS[@]}" -c "$TMP/sqlite3_base.c" -o "$TMP/sq_b.o"
run_cold sqlite3_no_tierA --cpu 2 --reps 7 --perf-reps 5 -- "$CC" "${SQ_FLAGS[@]}" -c "$TMP/sqlite3_no_tierA.c" -o "$TMP/sq_nt.o"

# --- 2. shell ---
SH_FLAGS=(-O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite")
run_ps shell_base "$TMP/shell_base.c" "${SH_FLAGS[@]}"
run_ps shell_no_tierA "$TMP/shell_no_tierA.c" "${SH_FLAGS[@]}"
run_ps shell_no_tierB "$TMP/shell_no_tierB.c" "${SH_FLAGS[@]}"

# --- 3. raddbg (10 variants) ---
RAD_COMMON=(
  -O0 -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0
  -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0
  -DBUILD_TITLE_STRING_LITERAL='"raddbg"'
  -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system"
)
for v in \
  raddbg_base \
  raddbg_no_tierA_all29 \
  raddbg_no_tierA_rawbytes6 \
  raddbg_no_tierA_resid23 \
  raddbg_no_tierB_raw_macrofree \
  raddbg_no_zydis_flat20 \
  raddbg_no_zydis_enc_instr \
  raddbg_no_zydis_istr_defs \
  raddbg_no_zydis_filters \
  raddbg_no_zydis_operand_defs; do
  run_ps "$v" "$TMP/$v/raddbg/raddbg_main.c" -I"$TMP/$v" "${RAD_COMMON[@]}"
done

for v in \
  raddbg_base \
  raddbg_no_tierA_all29 \
  raddbg_no_tierA_rawbytes6 \
  raddbg_no_tierB_raw_macrofree \
  raddbg_no_zydis_flat20; do
  run_cold "$v" --cpu 2 --reps 7 --perf-reps 5 -- \
    "$CC" -I"$TMP/$v" "${RAD_COMMON[@]}" -c "$TMP/$v/raddbg/raddbg_main.c" -o "$TMP/${v}_c.o"
done

# --- 4. musl: iconv.c standalone --perf-stages + full musl1336 cold (direct perf stat, NO 254-arg truncation!) ---
MUSL_GEN="$CORP/musl-generated"
run_ps musl_iconv_base "$TMP/musl_base/src/locale/iconv.c" -w -std=c99 -D_XOPEN_SOURCE=700 \
  -I"$TMP/musl_base/arch/x86_64" -I"$TMP/musl_base/arch/generic" -I"$MUSL_GEN/obj/src/internal" \
  -I"$TMP/musl_base/src/include" -I"$TMP/musl_base/src/internal" -I"$MUSL_GEN/obj/include" \
  -I"$TMP/musl_base/include"

run_ps musl_iconv_stub "$TMP/musl_iconv_stub/src/locale/iconv.c" -w -std=c99 -D_XOPEN_SOURCE=700 \
  -I"$TMP/musl_iconv_stub/arch/x86_64" -I"$TMP/musl_iconv_stub/arch/generic" -I"$MUSL_GEN/obj/src/internal" \
  -I"$TMP/musl_iconv_stub/src/include" -I"$TMP/musl_iconv_stub/src/internal" -I"$MUSL_GEN/obj/include" \
  -I"$TMP/musl_iconv_stub/include"

run_musl_full() {
  local name="$1"; local root="$2"
  local out="$RES/cold_${name}.txt"
  local odir="$TMP/out_${name}"
  mkdir -p "$odir"
  local files=()
  while IFS= read -r p; do
    local rel="${p#$CORP/libc/musl/}"
    files+=("$root/$rel")
  done < "$MUSL_LIST"
  echo "=== MUSL FULL COLD [$name] (${#files[@]} files) ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    WB="$1"; CC="$2"; ROOT="$3"; GEN="$4"; ODIR="$5"; shift 5
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    "$WB" --cpu 2 --reps 7 --perf-reps 0 -C "$ODIR" -- "$CC" -w -std=c99 -D_XOPEN_SOURCE=700 \
      -I"$ROOT/arch/x86_64" -I"$ROOT/arch/generic" -I"$GEN/obj/src/internal" \
      -I"$ROOT/src/include" -I"$ROOT/src/internal" -I"$GEN/obj/include" \
      -I"$ROOT/include" -c "$@"
    echo "--- direct perf stat -r 5 (all 1336 files) ---"
    (cd "$ODIR" && taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,branches:u,branch-misses:u -- \
      "$CC" -w -std=c99 -D_XOPEN_SOURCE=700 \
      -I"$ROOT/arch/x86_64" -I"$ROOT/arch/generic" -I"$GEN/obj/src/internal" \
      -I"$ROOT/src/include" -I"$ROOT/src/internal" -I"$GEN/obj/include" \
      -I"$ROOT/include" -c "$@") 2>&1
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WB" "$CC" "$root" "$MUSL_GEN" "$odir" "${files[@]}" > "$out" 2>&1
  grep -E '^(run |.*cycles:|.*instructions:|.*seconds time elapsed)' "$out"
}

run_musl_full musl1336_base "$TMP/musl_base"
run_musl_full musl1336_no_tierA "$TMP/musl_no_tierA"

echo "=== ALL CYCLE ATTRIBUTION RUNS COMPLETE ==="
