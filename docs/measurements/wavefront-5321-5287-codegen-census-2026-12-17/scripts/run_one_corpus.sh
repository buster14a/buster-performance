#!/usr/bin/env bash
set -euo pipefail
CORPUS="$1"
DIR="$HOME/buster-fast-bench/census-5321-5287"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
CDIR="$DIR/corpora"
RADF=(-O0 -c -D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")

SHM_ROOT="/dev/shm/census-5321-5287"
STOCK_OUT="$SHM_ROOT/stock/$CORPUS"
PROBE_OUT="$SHM_ROOT/probe/$CORPUS"
DUMP_DIR="$SHM_ROOT/dumps"
rm -rf "$STOCK_OUT" "$PROBE_OUT"
mkdir -p "$STOCK_OUT" "$PROBE_OUT" "$DUMP_DIR" "$DIR/logs" "$DIR/results"

SINGLE=1
case "$CORPUS" in
  sqlite3) FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION); FILES=("$CORP/sqlite/sqlite3.c") ;;
  shell)   FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite"); FILES=("$CORP/sqlite/shell.c") ;;
  raddbg)  FLAGS=("${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\""); FILES=("$RAD/src/raddbg/raddbg_main.c") ;;
  radbin)  FLAGS=("${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\""); FILES=("$RAD/src/radbin/radbin_main.c") ;;
  lnk)     FLAGS=("${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\""); FILES=("$RAD/src/linker/lnk.c") ;;
  lua)     SINGLE=0; mapfile -t FILES < "$CDIR/lua33.list"; FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c) ;;
  musl)    SINGLE=0; mapfile -t FILES < "$CDIR/musl1336.list"; FLAGS=(-w -std=c99 -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c) ;;
  *) echo "unknown corpus: $CORPUS" >&2; exit 2 ;;
esac

# Hold 1: Stock reference compile + perf stat (4 HW events, verify 100.00% running share)
EXCLUSIVE_OWNER="agy-5321-5287" \
EXCLUSIVE_TITLE="Census #5321/#5287 stock+perf ($CORPUS)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5321" \
~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c '
  set -euo pipefail
  META="$1"; PJSON="$2"; OUT="$3"; SINGLE="$4"; CORPUS="$5"; BIN="$6"; shift 6
  {
    echo "=== STOCK BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } > "$META"
  cd "$OUT"
  if [ "$SINGLE" = "1" ]; then
    taskset -c 2 perf stat -j -o "$PJSON" -e cycles:u,instructions:u,branches:u,branch-misses:u "$BIN" "$@" -o "$OUT/${CORPUS}.o"
  else
    taskset -c 2 perf stat -j -o "$PJSON" -e cycles:u,instructions:u,branches:u,branch-misses:u "$BIN" "$@"
  fi
  {
    echo "=== STOCK AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } >> "$META"
' _ "$DIR/logs/${CORPUS}.stock.meta" "$DIR/logs/${CORPUS}.stock.perf.json" "$STOCK_OUT" "$SINGLE" "$CORPUS" "$DIR/bin/buster-wf-cc-stock" "${FLAGS[@]}" "${FILES[@]}" \
  2> "$DIR/logs/${CORPUS}.stock.err"

# Hold 2: Census probe compile + dump + perf stat (verify 100.00% running share)
EXCLUSIVE_OWNER="agy-5321-5287" \
EXCLUSIVE_TITLE="Census #5321/#5287 probe+dump ($CORPUS)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5321" \
~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c '
  set -euo pipefail
  META="$1"; PJSON="$2"; OUT="$3"; SINGLE="$4"; CORPUS="$5"; BIN="$6"; DUMP="$7"; shift 7
  {
    echo "=== PROBE BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } > "$META"
  cd "$OUT"
  if [ "$SINGLE" = "1" ]; then
    taskset -c 2 perf stat -j -o "$PJSON" -e cycles:u,instructions:u,branches:u,branch-misses:u "$BIN" --census-dump "$DUMP" "$@" -o "$OUT/${CORPUS}.o"
  else
    taskset -c 2 perf stat -j -o "$PJSON" -e cycles:u,instructions:u,branches:u,branch-misses:u "$BIN" --census-dump "$DUMP" "$@"
  fi
  {
    echo "=== PROBE AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } >> "$META"
' _ "$DIR/logs/${CORPUS}.probe.meta" "$DIR/logs/${CORPUS}.probe.perf.json" "$PROBE_OUT" "$SINGLE" "$CORPUS" "$DIR/bin/buster-wf-cc-census" "$DUMP_DIR/${CORPUS}.wfm" "${FLAGS[@]}" "${FILES[@]}" \
  2> "$DIR/logs/${CORPUS}.probe.err"

# Verify 100% SHA-256 byte-identical .o outputs!
# For lnk (embeds __TIME__), if different seconds caused 1..8B __TIME__ diff, run a single same-second back-to-back check too.
VERIFY_OK=0
if diff -rq "$STOCK_OUT" "$PROBE_OUT" >/dev/null 2>&1; then
  VERIFY_OK=1
elif [ "$CORPUS" = "lnk" ] || [ "$CORPUS" = "raddbg" ]; then
  EXCLUSIVE_OWNER="agy-5321-5287" \
  EXCLUSIVE_TITLE="Census #5321/#5287 $CORPUS same-sec SHA-256 check" \
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5321" \
  ~/buster-fast-bench/exclusive.sh timeout -k 5 30 bash -c '
    set -euo pipefail
    CORPUS="$1"; SOUT="$2"; POUT="$3"; SBIN="$4"; PBIN="$5"; DUMP="$6"; shift 6
    # Wait until first 200ms of a wall-clock second so both compiles share identical __TIME__
    while [ "$(date +%N | sed "s/^0*//")" -gt 200000000 ]; do sleep 0.05; done
    taskset -c 2 "$SBIN" "$@" -o "$SOUT/${CORPUS}.o"
    taskset -c 2 "$PBIN" --census-dump "$DUMP" "$@" -o "$POUT/${CORPUS}.o"
  ' _ "$CORPUS" "$STOCK_OUT" "$PROBE_OUT" "$DIR/bin/buster-wf-cc-stock" "$DIR/bin/buster-wf-cc-census" "$DUMP_DIR/${CORPUS}.wfm" "${FLAGS[@]}" "${FILES[@]}" \
    2> "$DIR/logs/${CORPUS}.samesec.err"
  if diff -rq "$STOCK_OUT" "$PROBE_OUT" >/dev/null 2>&1; then
    VERIFY_OK=1
  fi
fi

if [ "$VERIFY_OK" = "1" ]; then
  N_OBJS=$(find "$PROBE_OUT" -name '*.o' | wc -l)
  HASH_S=$(cd "$STOCK_OUT" && find . -name '*.o' -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum | awk '{print $1}')
  HASH_P=$(cd "$PROBE_OUT" && find . -name '*.o' -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum | awk '{print $1}')
  if [ "$HASH_S" != "$HASH_P" ]; then
    echo "FAIL: tree hash mismatch on $CORPUS" >&2
    exit 1
  fi
  echo "BYTE_IDENTICAL $CORPUS objs=$N_OBJS sha256=$HASH_P" | tee "$DIR/logs/${CORPUS}.verify"
else
  echo "FAIL: non-identical .o outputs on $CORPUS" >&2
  diff -rq "$STOCK_OUT" "$PROBE_OUT" >&2 || true
  exit 1
fi

# Verify 100.00% perf running share on both stock and probe
for kind in stock probe; do
  PJSON="$DIR/logs/${CORPUS}.${kind}.perf.json"
  grep -o '"pcnt-running" : [0-9.]*' "$PJSON" | awk -v c="$CORPUS" -v k="$kind" '
    { if ($3 + 0 < 100.0) { printf("FAIL perf running share %s %s: %s\n", c, k, $3) > "/dev/stderr"; exit 1 } n++ }
    END { if (n < 4) { printf("FAIL perf event count %s %s: %d\n", c, k, n) > "/dev/stderr"; exit 1 } printf("PERF_OK %s %s events=%d min_running=100.00%%\n", c, k, n) }
  ' | tee -a "$DIR/logs/${CORPUS}.verify"
done

# Hold 3: Run C analyzer on dump
EXCLUSIVE_OWNER="agy-5321-5287" \
EXCLUSIVE_TITLE="Analyze WFC1 dump ($CORPUS)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5321" \
~/buster-fast-bench/exclusive.sh timeout -k 5 60 \
  taskset -c 2 "$DIR/bin/wf_census_analyze" "$CORPUS" "$DUMP_DIR/${CORPUS}.wfm" "$DIR/results" \
  | tee "$DIR/logs/${CORPUS}.analyze.out"

rm -rf "$STOCK_OUT" "$PROBE_OUT"
