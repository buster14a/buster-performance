#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/census-5276-5245-5278-funcbody"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
STAGED="$HOME/buster-fast-bench/census-5254-5282-5289/corpora"
RAD="$STAGED/rad/raddebugger"
HDR="$STAGED/rad/headers"
mapfile -t LUA_FILES < "$STAGED/lua33.list"
mapfile -t MUSL_FILES < "$STAGED/musl1336.list"
RADF=(-D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -I"$HDR/system")

TMP="/dev/shm/wf_b1_v2_parstat"
rm -rf "$TMP"
mkdir -p "$TMP/stock" "$TMP/v2" "$TMP/s2" "$TMP/lua" "$TMP/musl" "$DIR/out/b1_hw"
trap 'rm -rf "$TMP"' EXIT

PAR_OUT="$DIR/out/b1_hw/parity_v2_s2.tsv"
STAT_OUT="$DIR/out/b1_hw/cold_perf_stat_v2_s2.tsv"
META_OUT="$DIR/out/b1_hw/parity_v2_s2.meta"

{
  echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "$META_OUT"

: > "$PAR_OUT"
verify_pair() {
  local corpus="$1" label="$2" d1="$3" d2="$4"
  python3 - "$corpus" "$label" "$d1" "$d2" >> "$PAR_OUT" <<'PY'
import pathlib, sys, hashlib
corpus, label, d1, d2 = sys.argv[1], sys.argv[2], pathlib.Path(sys.argv[3]), pathlib.Path(sys.argv[4])
f1 = sorted(f.relative_to(d1) for f in d1.rglob("*.o"))
f2 = sorted(f.relative_to(d2) for f in d2.rglob("*.o"))
assert f1 == f2, f"file list mismatch {corpus} {label}: {len(f1)} vs {len(f2)}"
exact = 0
time_only = 0
for rel in f1:
    a, b = (d1 / rel).read_bytes(), (d2 / rel).read_bytes()
    assert len(a) == len(b), f"size mismatch {corpus} {label} {rel}: {len(a)} vs {len(b)}"
    if a == b:
        exact += 1
    else:
        diffs = [i for i in range(len(a)) if a[i] != b[i]]
        ctx_a = a[max(0, diffs[0]-10):min(len(a), diffs[-1]+10)]
        ctx_b = b[max(0, diffs[0]-10):min(len(b), diffs[-1]+10)]
        assert b":" in ctx_a and b":" in ctx_b and len(diffs) <= 8, f"REAL DIFF {corpus} {label} {rel}: {len(diffs)}"
        time_only += 1
status = "BYTE_IDENTICAL" if time_only == 0 else "BYTE_IDENTICAL_EXCEPT_TIME"
print(f"{status}\t{corpus}\t{label}\tobjs={len(f1)}\texact={exact}\ttime_only={time_only}")
PY
}

check_corpus_parity() {
  local corpus="$1" single="$2"
  shift 2
  rm -rf "$TMP/stock" "$TMP/v2" "$TMP/s2"
  mkdir -p "$TMP/stock" "$TMP/v2" "$TMP/s2"
  for pair in "stock:stock-p0" "v2:cmov-v2-p0" "s2:cmov-s2-p0"; do
    local sub="${pair%%:*}" bname="${pair##*:}"
    (
      cd "$TMP/$sub"
      if [ "$single" = "1" ]; then
        taskset -c 2 "$DIR/bin/buster-wf-cc-${bname}" "$@" -o "$TMP/$sub/${corpus}.o"
      else
        taskset -c 2 "$DIR/bin/buster-wf-cc-${bname}" "$@"
      fi
    )
  done
  verify_pair "$corpus" "stock_vs_cmov_v2" "$TMP/stock" "$TMP/v2"
  verify_pair "$corpus" "stock_vs_cmov_s2" "$TMP/stock" "$TMP/s2"
}

check_corpus_parity sqlite3 1 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c"
check_corpus_parity shell   1 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c"
check_corpus_parity raddbg  1 -O0 -c "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"" "$RAD/src/raddbg/raddbg_main.c"
check_corpus_parity radbin  1 -O0 -c "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\"" "$RAD/src/radbin/radbin_main.c"
check_corpus_parity lnk     1 -O0 -c "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\"" "$RAD/src/linker/lnk.c"
check_corpus_parity lua     0 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"
check_corpus_parity musl    0 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
  -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" \
  -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" \
  -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}"

# Non-multiplexed 4-PMC cold perf stat -j (100.00% running share) for stock, cmov-v2, cmov-s2 (p0)
echo -e "corpus\tvariant\treps\tcycles_u\tinsns_u\tbranches_u\tbmiss_u\tmin_run_pct" > "$STAT_OUT"
run_stat() {
  local corpus="$1" var="$2" reps="$3" workdir="$4"
  shift 4
  local jf="$TMP/st_${corpus}_${var}.json"
  (
    cd "$workdir"
    taskset -c 2 perf stat -r "$reps" -j -e cycles:u,instructions:u,branches:u,branch-misses:u -- "$@" >/dev/null 2>"$jf"
  )
  python3 - "$corpus" "$var" "$reps" "$jf" >> "$STAT_OUT" <<'PY'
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
        pc = float(obj.get("pcnt-running", 100.0))
        if pc < min_pct: min_pct = pc
        vals[ev] = v
assert min_pct >= 99.5, f"Multiplexing detected! {corpus} {var} min_pct={min_pct}"
print(f"{corpus}\t{var}\t{reps}\t{vals.get('cycles:u',0):.0f}\t{vals.get('instructions:u',0):.0f}\t{vals.get('branches:u',0):.0f}\t{vals.get('branch-misses:u',0):.0f}\t{min_pct:.2f}")
PY
}

for VAR in stock cmov-v2 cmov-s2; do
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

{
  echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$META_OUT"

echo "=== PARITY ==="
cat "$PAR_OUT"
echo "=== COLD STAT V2/S2 ==="
cat "$STAT_OUT"
