#!/usr/bin/env bash
set -euo pipefail
CORPUS="$1"
DIR="$HOME/buster-fast-bench/census-5484-v4b-stream-entropy"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
STAGED="$HOME/buster-fast-bench/census-5254-5282-5289/corpora"
RAD="$STAGED/rad/raddebugger"
HDR="$STAGED/rad/headers"
mapfile -t LUA_FILES < "$STAGED/lua33.list"
mapfile -t MUSL_FILES < "$STAGED/musl1336.list"
RADF=(-O0 -c -D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -I"$HDR/system")

BIN="$DIR/bin/buster-wf-cc-stock"
OUT_DIR="$DIR/out/stock_ref"
TMP="/dev/shm/wf5484_v4b_stock_${CORPUS}"
rm -rf "$TMP"
mkdir -p "$TMP" "$OUT_DIR"
trap 'rm -rf "$TMP"' EXIT

SINGLE=1
case "$CORPUS" in
  sqlite3) FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION); FILES=("$CORP/sqlite/sqlite3.c") ;;
  shell)   FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite"); FILES=("$CORP/sqlite/shell.c") ;;
  raddbg)  FLAGS=("${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\""); FILES=("$RAD/src/raddbg/raddbg_main.c") ;;
  radbin)  FLAGS=("${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\""); FILES=("$RAD/src/radbin/radbin_main.c") ;;
  lnk)     FLAGS=("${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\""); FILES=("$RAD/src/linker/lnk.c") ;;
  lua)     SINGLE=0; FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c); FILES=("${LUA_FILES[@]}") ;;
  musl)    SINGLE=0; FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c); FILES=("${MUSL_FILES[@]}") ;;
  *) echo "unknown corpus: $CORPUS" >&2; exit 2 ;;
esac

EXCLUSIVE_OWNER="agy-5484-v4b" \
EXCLUSIVE_TITLE="Wavefront #5484 V4-B stock ref + cold 4-PMC ($CORPUS)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5484" \
~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  CORPUS="$1"; SINGLE="$2"; BIN="$3"; TMP="$4"; OUT_DIR="$5"; shift 5
  {
    echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) corpus=$CORPUS ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } > "$OUT_DIR/${CORPUS}.meta"
  cd "$TMP"
  REPS=7
  if [ "$CORPUS" = "raddbg" ] || [ "$CORPUS" = "musl" ]; then REPS=5; fi
  if [ "$SINGLE" = "1" ]; then
    taskset -c 2 perf stat -r "$REPS" -j -e cycles:u,instructions:u,branches:u,branch-misses:u \
      -- "$BIN" "$@" -o "$TMP/${CORPUS}.o" >/dev/null 2>"$OUT_DIR/${CORPUS}_cold_perf.json"
  else
    taskset -c 2 perf stat -r "$REPS" -j -e cycles:u,instructions:u,branches:u,branch-misses:u \
      -- "$BIN" "$@" >/dev/null 2>"$OUT_DIR/${CORPUS}_cold_perf.json"
  fi
  {
    echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) corpus=$CORPUS ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } >> "$OUT_DIR/${CORPUS}.meta"
' _ "$CORPUS" "$SINGLE" "$BIN" "$TMP" "$OUT_DIR" "${FLAGS[@]}" "${FILES[@]}"

(
  cd "$TMP"
  find . -name '*.o' -print0 | LC_ALL=C sort -z | xargs -0 sha256sum > "$OUT_DIR/${CORPUS}.o.sha256"
)
N_OBJS=$(wc -l < "$OUT_DIR/${CORPUS}.o.sha256")
TREE_HASH=$(sha256sum "$OUT_DIR/${CORPUS}.o.sha256" | awk '{print $1}')
python3 - "$CORPUS" "$N_OBJS" "$TREE_HASH" "$OUT_DIR/${CORPUS}_cold_perf.json" <<'PY' | tee -a "$OUT_DIR/summary.tsv"
import json, sys
corpus, n_objs, tree_hash, jf = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4]
vals = {}
min_pct = 100.0
with open(jf) as f:
    for line in f:
        line = line.strip()
        if not line.startswith("{"): continue
        obj = json.loads(line)
        ev = obj.get("event", "")
        v = float(obj.get("counter-value", "0"))
        pc = float(obj.get("pcnt-running", 100.0))
        if pc < min_pct: min_pct = pc
        vals[ev] = v
assert min_pct >= 99.5, f"Multiplexing on {corpus}: {min_pct}"
print(f"{corpus}\t{n_objs}\t{tree_hash}\t{vals.get('cycles:u',0):.0f}\t{vals.get('instructions:u',0):.0f}\t{vals.get('branches:u',0):.0f}\t{vals.get('branch-misses:u',0):.0f}\t{min_pct:.2f}")
PY
