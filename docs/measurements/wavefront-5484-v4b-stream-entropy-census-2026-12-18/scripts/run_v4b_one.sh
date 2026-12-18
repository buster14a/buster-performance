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

STOCK_BIN="$DIR/bin/buster-wf-cc-stock"
PROBE_BIN="$DIR/bin/buster-wf-v4b-census"
ANALYZE_BIN="$DIR/bin/wf_v4b_analyze"
OUT_DIR="$DIR/out/v4b_analysis"
TMP="/dev/shm/wf5484_v4b_run_${CORPUS}"
rm -rf "$TMP"
mkdir -p "$TMP/stock" "$TMP/probe" "$OUT_DIR"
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

# Single per-corpus exclusive.sh hold: run stock + probe back-to-back (so even __TIME__ matches!) + analyze!
EXCLUSIVE_OWNER="agy-5484-v4b" \
EXCLUSIVE_TITLE="Wavefront #5484 V4-B census probe + parity ($CORPUS)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5484" \
~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  CORPUS="$1"; SINGLE="$2"; SBIN="$3"; PBIN="$4"; ABIN="$5"; TMP="$6"; OUT_DIR="$7"; shift 7
  {
    echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) corpus=$CORPUS ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } > "$OUT_DIR/${CORPUS}.meta"
  cd "$TMP/stock"
  if [ "$SINGLE" = "1" ]; then
    taskset -c 2 "$SBIN" "$@" -o "$TMP/stock/${CORPUS}.o"
  else
    taskset -c 2 "$SBIN" "$@"
  fi
  cd "$TMP/probe"
  if [ "$SINGLE" = "1" ]; then
    WF_V4B_DUMP="$TMP/${CORPUS}.v4b" taskset -c 2 "$PBIN" "$@" -o "$TMP/probe/${CORPUS}.o"
  else
    WF_V4B_DUMP="$TMP/${CORPUS}.v4b" taskset -c 2 "$PBIN" "$@"
  fi
  taskset -c 2 "$ABIN" "$CORPUS" "$TMP/${CORPUS}.v4b" "$OUT_DIR/${CORPUS}" > "$OUT_DIR/${CORPUS}.analyze.out"
  {
    echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) corpus=$CORPUS ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } >> "$OUT_DIR/${CORPUS}.meta"
' _ "$CORPUS" "$SINGLE" "$STOCK_BIN" "$PROBE_BIN" "$ANALYZE_BIN" "$TMP" "$OUT_DIR" "${FLAGS[@]}" "${FILES[@]}"

# Verify 100% SHA-256 .o parity (stock vs probe)
python3 - "$CORPUS" "$TMP/stock" "$TMP/probe" <<'PY' | tee "$OUT_DIR/${CORPUS}.parity"
import hashlib, pathlib, sys
corpus, sdir, pdir = sys.argv[1], pathlib.Path(sys.argv[2]), pathlib.Path(sys.argv[3])
sfiles = sorted(f.relative_to(sdir) for f in sdir.rglob("*.o"))
pfiles = sorted(f.relative_to(pdir) for f in pdir.rglob("*.o"))
assert sfiles == pfiles, f"file list mismatch: {len(sfiles)} vs {len(pfiles)}"
h_stock = hashlib.sha256()
h_probe = hashlib.sha256()
exact = 0
time_only = 0
for rel in sfiles:
    a, b = (sdir / rel).read_bytes(), (pdir / rel).read_bytes()
    assert len(a) == len(b), f"size mismatch {rel}: {len(a)} vs {len(b)}"
    ha, hb = hashlib.sha256(a).hexdigest(), hashlib.sha256(b).hexdigest()
    h_stock.update(f"{rel}\0{ha}\n".encode())
    h_probe.update(f"{rel}\0{hb}\n".encode())
    if a == b:
        exact += 1
    else:
        diffs = [i for i in range(len(a)) if a[i] != b[i]]
        ctx_a = a[max(0, diffs[0]-10):min(len(a), diffs[-1]+10)]
        ctx_b = b[max(0, diffs[0]-10):min(len(b), diffs[-1]+10)]
        assert b":" in ctx_a and b":" in ctx_b and len(diffs) <= 8, f"REAL DIFF {rel}: {len(diffs)} bytes {ctx_a!r} vs {ctx_b!r}"
        time_only += 1
        print(f"PARITY_TIME_TICK\t{corpus}\t{rel}\tdiffs={len(diffs)}\ta={ctx_a!r}\tb={ctx_b!r}")
status = "BYTE_IDENTICAL" if time_only == 0 else "BYTE_IDENTICAL_EXCEPT_TIME"
print(f"{status}\t{corpus}\tobjs={len(sfiles)}\texact={exact}\ttime_only={time_only}\tstock_tree_sha256={h_stock.hexdigest()}\tprobe_tree_sha256={h_probe.hexdigest()}")
PY
cat "$OUT_DIR/${CORPUS}.analyze.out"
