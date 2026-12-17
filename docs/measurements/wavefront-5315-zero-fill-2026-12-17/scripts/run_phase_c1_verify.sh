#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/5315-agy"
BASE="$DIR/bin/buster-wf-cc-base"
HEAD="$DIR/bin/buster-wf-cc-head"
GATES="$DIR/bin/wf_gates"
ZF="$DIR/scripts/zerofill.py"
REPO="$DIR/new_repo"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"
RES="$DIR/results/verify"
TMP="/dev/shm/wf_5315_verify_$$"
GTMP="$DIR/wf_gates_tmp"

mkdir -p "$RES" "$TMP"
rm -rf "$GTMP"
trap 'rm -rf "$TMP" "$GTMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5315
  EXCLUSIVE_TITLE="Wavefront #5315 Phase C.1 object diff + zerofill.py + wf_gates"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5315"
)

# Hold 1: Compare base vs head objects across all 7 corpora + resources.c + campaign.c + zero-fill/run.sh + overflow check
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  BASE="$1"; HEAD="$2"; ZF="$3"; REPO="$4"; CLANG="$5"; CORP="$6"; RAD="$7"; HDR="$8"; LUA_LIST="$9"; MUSL_LIST="${10}"; RES="${11}"; TMP="${12}"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6

  text_sz() {
    local hex
    hex=$(readelf -SW "$1" | sed -n "s/.*\] \.text *PROGBITS *[0-9a-f]* *[0-9a-f]* *\([0-9a-f]*\).*/\1/p")
    printf "%d" "0x${hex:-0}"
  }

  cmp_one() {
    local name="$1"; shift
    "$BASE" "$@" -o "$TMP/${name}_b.o"
    "$HEAD" "$@" -o "$TMP/${name}_h.o"
    local tb th id zf_runs
    tb=$(text_sz "$TMP/${name}_b.o")
    th=$(text_sz "$TMP/${name}_h.o")
    if cmp -s "$TMP/${name}_b.o" "$TMP/${name}_h.o"; then
      id="BYTE-IDENTICAL"
    else
      # Retry once in case __TIME__ ticked on RAD
      "$BASE" "$@" -o "$TMP/${name}_b.o"
      "$HEAD" "$@" -o "$TMP/${name}_h.o"
      tb=$(text_sz "$TMP/${name}_b.o")
      th=$(text_sz "$TMP/${name}_h.o")
      if cmp -s "$TMP/${name}_b.o" "$TMP/${name}_h.o"; then id="BYTE-IDENTICAL"; else id="CHANGED"; fi
    fi
    zf_runs=$(python3 "$ZF" 64 "$TMP/${name}_h.o")
    local diff_b=$((th - tb))
    local pct
    pct=$(python3 -c "print(f\"{(($th-$tb)/$tb*100) if $tb else 0.0:+.2f}%\")")
    printf "%-16s base=%8d head=%8d delta=%+8d (%7s) %-14s | %s\n" "$name" "$tb" "$th" "$diff_b" "$pct" "$id" "$zf_runs"
  }

  {
    echo "=== Single-TU .text & byte-identity comparison (threshold=512B / 64 qwords) ==="
    cmp_one sqlite3 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c"
    cmp_one sqlite3_default -w -c -I"$CORP/sqlite" "$CORP/sqlite/sqlite3.c"
    cmp_one shell -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c"
    cmp_one raddbg -O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='\''"raddbg"'\'' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/raddbg/raddbg_main.c"
    cmp_one radbin -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='\''"radbin"'\'' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/radbin/radbin_main.c"
    cmp_one lnk -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='\''"radlink"'\'' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/linker/lnk.c"
    cmp_one resources -w -c -I"$REPO/src" "$REPO/tests/arena/resources.c"
    cmp_one campaign -w -c -I"$REPO/src" "$REPO/tests/ci/campaign.c"

    echo ""
    echo "=== Batch corpora byte-identity & zerofill.py 64 ==="
    mkdir -p "$TMP/lua_b" "$TMP/lua_h" "$TMP/musl_b" "$TMP/musl_h"
    mapfile -t LFILES < "$LUA_LIST"
    (cd "$TMP/lua_b" && "$BASE" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LFILES[@]}")
    (cd "$TMP/lua_h" && "$HEAD" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LFILES[@]}")
    diff -rq "$TMP/lua_b" "$TMP/lua_h" && echo "lua33 (33/33): BYTE-IDENTICAL"
    lua_nz=$(python3 "$ZF" 64 "$TMP/lua_h"/*.o | grep -v "runs of >= 64 stores: 0," || true)
    echo "lua33 zerofill.py 64 nonzero: ${lua_nz:-0}"

    mapfile -t MFILES < "$MUSL_LIST"
    MFLAGS=(-w -std=c99 -D_XOPEN_SOURCE=700
      -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
      -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
      -I"$CORP/libc/musl/include")
    (cd "$TMP/musl_b" && "$BASE" "${MFLAGS[@]}" -c "${MFILES[@]}")
    (cd "$TMP/musl_h" && "$HEAD" "${MFLAGS[@]}" -c "${MFILES[@]}")
    diff -rq "$TMP/musl_b" "$TMP/musl_h" && echo "musl1336 (1336/1336): BYTE-IDENTICAL"
    musl_nz=$(python3 "$ZF" 64 "$TMP/musl_h"/*.o | grep -v "runs of >= 64 stores: 0," || true)
    echo "musl1336 zerofill.py 64 nonzero: ${musl_nz:-0}"

    echo ""
    echo "=== Growing N zero-fill ladder (64 B .. 64 MiB) ==="
    for n in 64 256 504 512 520 4096 65536 1048576 16777216 67108864; do
      printf "void use(char *p);\nvoid f(void) { char b[%d] = { 0 }; use(b); }\n" "$n" > "$TMP/z$n.c"
      if "$BASE" -c "$TMP/z$n.c" -o "$TMP/zb$n.o" 2>"$TMP/zb$n.err"; then
        wb=$(text_sz "$TMP/zb$n.o")
      else
        wb="FAIL: $(cat "$TMP/zb$n.err")"
      fi
      if "$HEAD" -c "$TMP/z$n.c" -o "$TMP/zh$n.o" 2>"$TMP/zh$n.err"; then
        wh=$(text_sz "$TMP/zh$n.o")
      else
        wh="FAIL: $(cat "$TMP/zh$n.err")"
      fi
      printf "N=%9d | base=%-52s | head=%s\n" "$n" "$wb" "$wh"
    done

    echo ""
    echo "=== Overflow guard check (2 GiB - 1 local must fail cleanly) ==="
    printf "void use(char *p);\nvoid f(void) { char b[2147483640] = { 0 }; use(b); }\n" > "$TMP/ovf.c"
    if "$HEAD" -c "$TMP/ovf.c" -o "$TMP/ovf.o" 2>"$TMP/ovf.err"; then
      echo "ERROR: expected overflow failure!" >&2
      exit 1
    else
      echo "overflow refused cleanly: $(cat "$TMP/ovf.err")"
    fi

    echo ""
    echo "=== zf_check_boundaries rep stos count ==="
    "$HEAD" -c -w "$REPO/tests/wavefront/values/zero_fill.c" -o "$TMP/zf.o"
    echo "zf_check_boundaries rep stosq count = $(objdump -d "$TMP/zf.o" | sed -n "/<zf_check_boundaries>:/,/^$/p" | grep -c "rep stos")"
    echo "zf_check_deep_expr_clit rep stosq count = $(objdump -d "$TMP/zf.o" | sed -n "/<zf_check_deep_expr_clit>:/,/^$/p" | grep -c "rep stos")"
    echo "zf_check_deep_expr_stmt_expr rep stosq count = $(objdump -d "$TMP/zf.o" | sed -n "/<zf_check_deep_expr_stmt_expr>:/,/^$/p" | grep -c "rep stos")"
  } | tee "$RES/object_diff.txt"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$BASE" "$HEAD" "$ZF" "$REPO" "$CLANG" "$CORP" "$RAD" "$HDR" "$LUA_LIST" "$MUSL_LIST" "$RES" "$TMP"

# Holds 2..10: Run all 9 wf_gates individually (short per-gate holds so CI/others never wait!)
GATE_ARGS=(
  --repo "$REPO"
  --tmp "$GTMP"
  --keep-tmp
  --clang "$CLANG"
  --ctest "$HOME/buster-fast-bench/4961-fable52/corpora/ctest"
  --lua "$HOME/buster-fast-bench/4961-fable52/corpora/lua-src"
  --lua-scripts "$HOME/buster-fast-bench/4961-fable52/corpora/lua"
  --rad "$HOME/buster-fast-bench/4961-fable52/corpora/rad"
)

rm -f "$RES/wf_gates.log"
for g in build self tile ctest sqlite lua musl rad san; do
  echo "=== Running wf_gates --only $g ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 300 \
    "$GATES" "${GATE_ARGS[@]}" --only "$g" | tee -a "$RES/wf_gates.log"
done

# Hold 11: ./build.sh check-call-graph --config Release
echo "=== Running ./build.sh check-call-graph --config Release ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  cd "$1"
  ./build.sh --config Release
  ./build/compiler test-call-graph
  ./build.sh check-call-graph --config Release
' _ "$REPO" | tee "$RES/call_graph.log"

echo "=== PHASE C.1 VERIFICATION ALL PASS ==="
