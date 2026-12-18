#!/usr/bin/env bash
set -euo pipefail
MODE="$1" # stages | coldstat
DIR="$HOME/buster-fast-bench/census-5276-5245-5278-funcbody"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
STAGED="$HOME/buster-fast-bench/census-5254-5282-5289/corpora"
RAD="$STAGED/rad/raddebugger"
HDR="$STAGED/rad/headers"
mapfile -t LUA_FILES < "$STAGED/lua33.list"
mapfile -t MUSL_FILES < "$STAGED/musl1336.list"
RADF=(-D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -I"$HDR/system")

TMP="/dev/shm/wf_st_${MODE}"
rm -rf "$TMP"
mkdir -p "$TMP/lua" "$TMP/musl" "$DIR/out/b1_hw"
trap 'rm -rf "$TMP"' EXIT

if [ "$MODE" = "stages" ]; then
  OUT="$DIR/out/b1_hw/perf_stages_stock_vs_cmov.txt"
  {
    echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } > "$OUT"

  for VAR in stock cmov; do
    BIN="$DIR/bin/buster-wf-${VAR}-g"
    echo "" >> "$OUT"
    echo "================ --perf-stages ($VAR) ================" >> "$OUT"
    echo "--- sqlite3 ($VAR) ---" >> "$OUT"
    taskset -c 2 "$BIN" --perf-stages 5 "$CORP/sqlite/sqlite3.c" "$TMP/sq.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION >> "$OUT" 2>&1
    echo "--- shell ($VAR) ---" >> "$OUT"
    taskset -c 2 "$BIN" --perf-stages 5 "$CORP/sqlite/shell.c" "$TMP/sh.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" >> "$OUT" 2>&1
    echo "--- raddbg ($VAR) ---" >> "$OUT"
    taskset -c 2 "$BIN" --perf-stages 5 "$RAD/src/raddbg/raddbg_main.c" "$TMP/rad.o" "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"" >> "$OUT" 2>&1
    echo "--- radbin ($VAR) ---" >> "$OUT"
    taskset -c 2 "$BIN" --perf-stages 5 "$RAD/src/radbin/radbin_main.c" "$TMP/rb.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\"" >> "$OUT" 2>&1
    echo "--- lnk ($VAR) ---" >> "$OUT"
    taskset -c 2 "$BIN" --perf-stages 5 "$RAD/src/linker/lnk.c" "$TMP/lnk.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\"" >> "$OUT" 2>&1
  done

  {
    echo ""
    echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } >> "$OUT"
  echo "DONE stages"
elif [ "$MODE" = "coldstat" ]; then
  # Non-multiplexed 4-PMC cold perf stat -j across all 7 corpora (stock vs cmov, p0)
  OUT="$DIR/out/b1_hw/cold_perf_stat.tsv"
  echo -e "corpus\tvariant\treps\tcycles_u\tinsns_u\tbranches_u\tbmiss_u\tmin_run_pct" > "$OUT"
  run_stat() {
    local corpus="$1" var="$2" reps="$3" workdir="$4"
    shift 4
    local jf="$TMP/st_${corpus}_${var}.json"
    (
      cd "$workdir"
      taskset -c 2 perf stat -r "$reps" -j -e cycles:u,instructions:u,branches:u,branch-misses:u -- "$@" >/dev/null 2>"$jf"
    )
    python3 - "$corpus" "$var" "$reps" "$jf" >> "$OUT" <<'PY'
import json, sys
corpus, var, reps, jf = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4]
vals = {}
min_pct = 100.0
with open(jf) as f:
    for line in f:
        line = line.strip()
        if not line or not line.startswith("{"): continue
        obj = json.loads(line)
        ev = obj.get("event", "")
        v = float(obj.get("counter-value", "0"))
        pct = float(obj.get("event-runtime", 0))
        pc = float(obj.get("pcnt-running", 100.0))
        if pc < min_pct: min_pct = pc
        vals[ev] = v
assert min_pct >= 99.5, f"Multiplexing detected! {corpus} {var} min_pct={min_pct}"
print(f"{corpus}\t{var}\t{reps}\t{vals.get('cycles:u',0):.0f}\t{vals.get('instructions:u',0):.0f}\t{vals.get('branches:u',0):.0f}\t{vals.get('branch-misses:u',0):.0f}\t{min_pct:.2f}")
PY
  }

  for VAR in stock cmov; do
    BIN="$DIR/bin/buster-wf-cc-${VAR}-p0"
    run_stat sqlite3 "$VAR" 11 "$TMP" "$BIN" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq.o"
    run_stat shell   "$VAR" 11 "$TMP" "$BIN" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$TMP/sh.o"
    run_stat raddbg  "$VAR"  7 "$TMP" "$BIN" -O0 -c "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/rad.o"
    run_stat radbin  "$VAR" 11 "$TMP" "$BIN" -O0 -c "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\"" "$RAD/src/radbin/radbin_main.c" -o "$TMP/rb.o"
    run_stat lnk     "$VAR" 11 "$TMP" "$BIN" -O0 -c "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\"" "$RAD/src/linker/lnk.c" -o "$TMP/lnk.o"
    run_stat lua     "$VAR" 11 "$TMP/lua" "$BIN" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"
    run_stat musl    "$VAR"  7 "$TMP/musl" "$BIN" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
      -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" \
      -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" \
      -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}"
  done
  cat "$OUT"
  echo "DONE coldstat"
fi
