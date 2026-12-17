#!/usr/bin/env bash
# Uninstrumented perf record captures on stock-buster-wf-cc (CPU 2, exclusive.sh per capture).
# Enforces PERF_RECORD_THROTTLE == 0 on every capture and deletes binary perf.data after extracting text reports.
set -euo pipefail
BASE="/home/david/buster-fast-bench/census-5225-preamble"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
BIN="$BASE/build/stock-buster-wf-cc"
RUN="$BASE/tools/run_locked.sh"
LOG="$BASE/out/hygiene_perf_record.log"
SHM="/dev/shm/census-5225-perfrec"
OUT="$BASE/out/perfrec"
mkdir -p "$OUT" "$SHM/musl" "$SHM/lua" "$SHM/ctest"

MUSL_FLAGS="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$CORP/libc/musl/arch/x86_64 -I$CORP/libc/musl/arch/generic -I$CORP/musl-generated/obj/src/internal -I$CORP/libc/musl/src/include -I$CORP/libc/musl/src/internal -I$CORP/musl-generated/obj/include -I$CORP/libc/musl/include -c"
LUA_FLAGS="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c"
CTEST_FLAGS="-w -c"

do_capture() {
  local tag="$1"
  local ev="$2"
  local period="$3"
  local reps="$4"
  local workdir="$5"
  local flags="$6"
  local list_file="$7"
  local pdata="$SHM/${tag}.perf.data"
  rm -f "$pdata"

  $RUN "perfrec-$tag" "$LOG" bash -c "
    set -euo pipefail
    cd '$workdir'
    export _P_BIN='$BIN' _P_REPS='$reps' _P_LIST='$list_file' _P_FLAGS='$flags'
    taskset -c 2 perf record -o '$pdata' -e '$ev' -c '$period' -- bash -c '
      set -euo pipefail
      FILES=\$(cat \"\$_P_LIST\")
      for _i in \$(seq 1 \"\$_P_REPS\"); do
        \"\$_P_BIN\" \$_P_FLAGS \$FILES
      done
    '
  "

  # Check PERF_RECORD_THROTTLE == 0 strictly!
  local throttle_cnt
  throttle_cnt=$(perf report -D -i "$pdata" 2>/dev/null | grep -c 'PERF_RECORD_THROTTLE' || true)
  local lost_cnt
  lost_cnt=$(perf report -D -i "$pdata" 2>/dev/null | grep -c 'PERF_RECORD_LOST' || true)
  echo "CAPTURE $tag ev=$ev period=$period reps=$reps throttle=$throttle_cnt lost=$lost_cnt" | tee -a "$OUT/throttle_check.log"
  if [ "$throttle_cnt" != "0" ] || [ "$lost_cnt" != "0" ]; then
    echo "FAIL: non-zero throttle/lost on $tag (throttle=$throttle_cnt lost=$lost_cnt)" >&2
    rm -f "$pdata"
    exit 1
  fi
  perf report -i "$pdata" --stdio --no-children -n --percent-limit 0.02 --dsos=stock-buster-wf-cc > "$OUT/${tag}_flat.txt" 2>&1
  perf report -i "$pdata" --stdio --no-children -n --percent-limit 0.05 > "$OUT/${tag}_all.txt" 2>&1
  rm -f "$pdata"
}

TARGET="${1:-all}"
if [ "$TARGET" = "musl" ] || [ "$TARGET" = "all" ]; then
  do_capture "musl_cycles_u"      "cycles:u"                    180001 25 "$SHM/musl" "$MUSL_FLAGS" "$BASE/corpora/musl1336.list"
  do_capture "musl_insns_u"       "instructions:u"              450007 25 "$SHM/musl" "$MUSL_FLAGS" "$BASE/corpora/musl1336.list"
  do_capture "musl_l1d_miss_u"    "L1-dcache-load-misses:u"      15013 25 "$SHM/musl" "$MUSL_FLAGS" "$BASE/corpora/musl1336.list"
  do_capture "musl_l2_dc_miss_u"  "cpu/event=0x64,umask=0x08/u"   2503 25 "$SHM/musl" "$MUSL_FLAGS" "$BASE/corpora/musl1336.list"
fi
if [ "$TARGET" = "lua" ] || [ "$TARGET" = "all" ]; then
  do_capture "lua_cycles_u"       "cycles:u"                    180001 60 "$SHM/lua"  "$LUA_FLAGS"  "$BASE/corpora/lua33.list"
  do_capture "lua_insns_u"        "instructions:u"              450007 60 "$SHM/lua"  "$LUA_FLAGS"  "$BASE/corpora/lua33.list"
  do_capture "lua_l1d_miss_u"     "L1-dcache-load-misses:u"      10007 60 "$SHM/lua"  "$LUA_FLAGS"  "$BASE/corpora/lua33.list"
  do_capture "lua_l2_dc_miss_u"   "cpu/event=0x64,umask=0x08/u"   2003 60 "$SHM/lua"  "$LUA_FLAGS"  "$BASE/corpora/lua33.list"
fi
if [ "$TARGET" = "ctest" ] || [ "$TARGET" = "all" ]; then
  do_capture "ctest_cycles_u"     "cycles:u"                    180001 40 "$SHM/ctest" "$CTEST_FLAGS" "$BASE/corpora/ctest220.list"
fi
echo "ALL_PERF_RECORD_CAPTURES_DONE target=$TARGET"
