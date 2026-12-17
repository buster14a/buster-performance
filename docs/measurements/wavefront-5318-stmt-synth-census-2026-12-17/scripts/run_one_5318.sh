#!/usr/bin/env bash
set -euo pipefail
CORPUS="$1"
DIR=~/buster-fast-bench/5318-agy
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger
HDR=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers
mapfile -t LUA_FILES < ~/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list
mapfile -t MUSL_FILES < ~/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list
RADF=(-O0 -c -D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")

STOCK_OUT="/dev/shm/wf5318/stock/$CORPUS"
PROBE_OUT="/dev/shm/wf5318/probe/$CORPUS"
DUMP_DIR="/dev/shm/wf5318/dumps"
rm -rf "$STOCK_OUT" "$PROBE_OUT"
mkdir -p "$STOCK_OUT" "$PROBE_OUT" "$DUMP_DIR" "$DIR/logs"

SINGLE=1
case "$CORPUS" in
  sqlite3) FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION); FILES=("$CORP/sqlite/sqlite3.c") ;;
  shell)   FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite"); FILES=("$CORP/sqlite/shell.c") ;;
  raddbg)  FLAGS=("${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\""); FILES=("$RAD/src/raddbg/raddbg_main.c") ;;
  radbin)  FLAGS=("${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\""); FILES=("$RAD/src/radbin/radbin_main.c") ;;
  lnk)     FLAGS=("${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\""); FILES=("$RAD/src/linker/lnk.c") ;;
  lua)     SINGLE=0; FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c); FILES=("${LUA_FILES[@]}") ;;
  musl)    SINGLE=0; FLAGS=(-w -std=c99 -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c); FILES=("${MUSL_FILES[@]}") ;;
  *) echo "unknown corpus: $CORPUS" >&2; exit 2 ;;
esac

# Hold 1: stock buster-wf-cc reference .o
EXCLUSIVE_OWNER="agy-5318" \
EXCLUSIVE_TITLE="Wavefront #5318 Step 0 stock ref ($CORPUS)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5318" \
~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c '
  set -euo pipefail
  OUT="$1"; SINGLE="$2"; CORPUS="$3"; BIN="$4"; shift 4
  cd "$OUT"
  if [ "$SINGLE" = "1" ]; then
    taskset -c 2 "$BIN" "$@" -o "$OUT/${CORPUS}.o"
  else
    taskset -c 2 "$BIN" "$@"
  fi
' _ "$STOCK_OUT" "$SINGLE" "$CORPUS" "$DIR/bin/buster-wf-cc-stock" "${FLAGS[@]}" "${FILES[@]}" \
  2> "$DIR/logs/${CORPUS}.stock.err"

# Hold 2: census probe + .o emission
EXCLUSIVE_OWNER="agy-5318" \
EXCLUSIVE_TITLE="Wavefront #5318 Step 0 census probe ($CORPUS)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5318" \
~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c '
  set -euo pipefail
  LOG_META="$1"; OUT="$2"; SINGLE="$3"; CORPUS="$4"; BIN="$5"; DUMP="$6"; shift 6
  {
    echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
  } > "$LOG_META"
  cd "$OUT"
  if [ "$SINGLE" = "1" ]; then
    taskset -c 2 "$BIN" --stmt5318-dump "$DUMP" "$@" -o "$OUT/${CORPUS}.o"
  else
    taskset -c 2 "$BIN" --stmt5318-dump "$DUMP" "$@"
  fi
  {
    echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
  } >> "$LOG_META"
' _ "$DIR/logs/${CORPUS}.meta" "$PROBE_OUT" "$SINGLE" "$CORPUS" "$DIR/bin/buster-wf-5318-census" "$DUMP_DIR/${CORPUS}.bin" "${FLAGS[@]}" "${FILES[@]}" \
  > "$DIR/logs/${CORPUS}.probe.out" 2> "$DIR/logs/${CORPUS}.probe.err"

# Verify 100% byte-identical .o outputs between stock main and census probe
if diff -rq "$STOCK_OUT" "$PROBE_OUT" >/dev/null 2>&1; then
  N_OBJS=$(find "$PROBE_OUT" -name '*.o' | wc -l)
  HASH_ALL=$(cd "$PROBE_OUT" && find . -name '*.o' -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum | awk '{print $1}')
  echo "BYTE_IDENTICAL $CORPUS objs=$N_OBJS tree_sha256=$HASH_ALL" | tee "$DIR/logs/${CORPUS}.verify"
else
  python3 - "$CORPUS" "$STOCK_OUT" "$PROBE_OUT" <<'PY' | tee "$DIR/logs/${CORPUS}.verify"
import pathlib, sys, hashlib
corpus, sdir, pdir = sys.argv[1], pathlib.Path(sys.argv[2]), pathlib.Path(sys.argv[3])
sfiles = sorted(f.relative_to(sdir) for f in sdir.rglob("*.o"))
pfiles = sorted(f.relative_to(pdir) for f in pdir.rglob("*.o"))
assert sfiles == pfiles, f"file list mismatch: {len(sfiles)} vs {len(pfiles)}"
for rel in sfiles:
    a, b = (sdir / rel).read_bytes(), (pdir / rel).read_bytes()
    assert len(a) == len(b), f"size mismatch {rel}: {len(a)} vs {len(b)}"
    diffs = [i for i in range(len(a)) if a[i] != b[i]]
    if diffs:
        # Only permitted if inside __TIME__ ("HH:MM:SS") string literal
        ctx_a = a[max(0, diffs[0]-8):min(len(a), diffs[-1]+8)]
        ctx_b = b[max(0, diffs[0]-8):min(len(b), diffs[-1]+8)]
        assert b":" in ctx_a and b":" in ctx_b and len(diffs) <= 8, f"unexpected diff in {rel}: {len(diffs)} bytes {ctx_a!r} vs {ctx_b!r}"
        print(f"BYTE_IDENTICAL_EXCEPT_TIME {corpus} file={rel} size={len(a)} diff_bytes={len(diffs)} stock={ctx_a!r} probe={ctx_b!r} probe_sha256={hashlib.sha256(b).hexdigest()}")
PY
fi
cat "$DIR/logs/${CORPUS}.probe.out"
rm -rf "$STOCK_OUT" "$PROBE_OUT"
