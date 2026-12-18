#!/usr/bin/env bash
set -euo pipefail
CORPUS="$1"
WORK="$HOME/buster-fast-bench/census-5491-fb-semantic-bmiss"
BIN="$WORK/bin"
DATA="$WORK/raw_data/$CORPUS"
OUTLOG="$WORK/raw/captures/$CORPUS"
mkdir -p "$DATA" "$OUTLOG"

CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
mapfile -t LUA_FILES < "$WORK/corpora/lua33.list"
mapfile -t MUSL_FILES < "$WORK/corpora/musl1336.list"

RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)

TMP="/dev/shm/c5491_cap_${CORPUS}_$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

case "$CORPUS" in
  sqlite3)
    RUNDIR="$TMP"; ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/out.o")
    REPS_CYC=160; REPS_LBR=240; REPS_IBS=320 ;;
  raddbg)
    RUNDIR="$TMP"; ARGS=("${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/out.o")
    REPS_CYC=50; REPS_LBR=80; REPS_IBS=100 ;;
  lnk)
    RUNDIR="$TMP"; ARGS=("${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/out.o")
    REPS_CYC=120; REPS_LBR=180; REPS_IBS=220 ;;
  lua33)
    RUNDIR="$TMP/lua"; mkdir -p "$RUNDIR"; ARGS=("${LUAF[@]}" "${LUA_FILES[@]}")
    REPS_CYC=160; REPS_LBR=240; REPS_IBS=320 ;;
  musl1336)
    RUNDIR="$TMP/musl"; mkdir -p "$RUNDIR"; ARGS=("${MUSLF[@]}" "${MUSL_FILES[@]}")
    REPS_CYC=60; REPS_LBR=100; REPS_IBS=120 ;;
  *) echo "Unknown corpus: $CORPUS" >&2; exit 2 ;;
esac

CMDFILE="$TMP/cmd.txt"
{ echo "@dir=$RUNDIR"; echo "$BIN/buster-wf-cc-g"; printf '%s\n' "${ARGS[@]}"; } > "$CMDFILE"

{
  echo "=== CORPUS=$CORPUS PRE-RUN $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "$OUTLOG/load.txt"

: > "$OUTLOG/throttle_check.txt"

rec_checked() {
  local tag="$1"
  local reps="$2"
  local per="$3"
  shift 3
  local df="$DATA/${tag}.data"
  local attempt=1
  while true; do
    taskset -c 15 perf record -q "$@" -c "$per" -o "$df" -- "$BIN/parrun" "$reps" 2 "$CMDFILE" >/dev/null 2>&1
    local thr
    thr=$(perf report -D -i "$df" 2>/dev/null | grep -c 'PERF_RECORD_THROTTLE' || true)
    if [[ "$thr" -eq 0 ]]; then
      local sz
      sz=$(stat -c%s "$df")
      printf "%s\t%s\treps=%d\tperiod=%d\tthrottle=%d\tbytes=%d\n" "$CORPUS" "$tag" "$reps" "$per" "$thr" "$sz" | tee -a "$OUTLOG/throttle_check.txt"
      break
    fi
    echo "RETRY $CORPUS/$tag: period=$per had throttle=$thr (attempt $attempt)" >&2
    if [[ "$attempt" -ge 4 ]]; then
      echo "FATAL: $CORPUS/$tag still throttled ($thr) at period=$per" >&2
      exit 1
    fi
    per=$((per * 2 + 1))
    attempt=$((attempt + 1))
  done
}

# Warmup
(cd "$RUNDIR" && taskset -c 2 "$BIN/buster-wf-cc-g" "${ARGS[@]}")

rec_checked cyc_u      "$REPS_CYC" 100003 -e cycles:u
rec_checked bmiss_lbr  "$REPS_LBR"   4001 -j any,u -e branch-misses:u
rec_checked ibs_op_cyc "$REPS_IBS" 120011 --raw-samples -e ibs_op//
rec_checked ibs_op_ops "$REPS_IBS" 400009 --raw-samples -e ibs_op/cnt_ctl=1/

{
  echo "=== CORPUS=$CORPUS POST-RUN $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$OUTLOG/load.txt"
echo "DONE_CAPTURE_$CORPUS"
