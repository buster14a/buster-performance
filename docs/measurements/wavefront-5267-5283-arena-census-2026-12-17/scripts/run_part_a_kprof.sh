#!/usr/bin/env bash
set -euo pipefail

CORPUS="$1"
WORK=~/buster-fast-bench/census-5267-5283
CC="$WORK/bin/buster-wf-cc"
PARRUN="$WORK/bin/parrun"
RAW="$WORK/raw/perf_a"
mkdir -p "$RAW"

OUT=/dev/shm/wf_kprof_${CORPUS}_$$
rm -rf "$OUT"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT

CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger
HDR=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers
mapfile -t LUA_FILES < ~/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list
mapfile -t MUSL_FILES < ~/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)
printf '#include <stdio.h>\nint main(void){printf("hi\\n");return 0;}\n' > "$OUT/hello.c"

RUNDIR="$OUT"
PERIOD=100003
case "$CORPUS" in
  sqlite)    ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$OUT/o.o"); REPS=50 ;;
  shell)     ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$OUT/o.o"); REPS=60 ;;
  raddbg)    ARGS=("${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$OUT/o.o"); REPS=10 ;;
  radbin)    ARGS=("${RADF[@]}" "$RAD/src/radbin/radbin_main.c" -o "$OUT/o.o"); REPS=25 ;;
  lnk)       ARGS=("${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$OUT/o.o"); REPS=25 ;;
  lua)       ARGS=("${LUAF[@]}" "${LUA_FILES[@]}"); RUNDIR="$OUT/lua"; mkdir -p "$RUNDIR"; REPS=40 ;;
  musl)      ARGS=("${MUSLF[@]}" "${MUSL_FILES[@]}"); RUNDIR="$OUT/musl"; mkdir -p "$RUNDIR"; REPS=10 ;;
  stdio_med) ARGS=(-O0 -c "$OUT/hello.c" -o "$OUT/o.o"); REPS=400 ;;
  *) echo "Unknown corpus: $CORPUS" >&2; exit 2 ;;
esac

CMDFILE="$OUT/cmd.txt"
{ echo "@dir=$RUNDIR"; echo "$CC"; printf '%s\n' "${ARGS[@]}"; } > "$CMDFILE"

rec_one() {
  local thp="$1"
  local tag="$2"
  local data="$OUT/rec_${tag}.data"
  PARRUN_THP="$thp" taskset -c 15 perf record -q -e cycles:k -c "$PERIOD" -g --call-graph fp -o "$data" -- "$PARRUN" "$REPS" 2 "$CMDFILE" >/dev/null
  local thr
  thr=$(perf report -D -i "$data" 2>/dev/null | grep -c 'PERF_RECORD_THROTTLE' || true)
  perf report -i "$data" --stdio --comm buster-wf-cc --percentage relative --no-children -n --percent-limit 0.2 > "$RAW/${CORPUS}.kprof_${tag}.txt" 2>/dev/null
  perf report -i "$data" --stdio --comm buster-wf-cc --percentage relative --call-graph folded,0.5 -n --percent-limit 0.5 > "$RAW/${CORPUS}.kcall_${tag}.txt" 2>/dev/null
  # Also dump exact sample sum for buster-wf-cc vs total
  local wf_s tot_s clr_line
  wf_s=$(perf script -i "$data" --comm buster-wf-cc 2>/dev/null | wc -l)
  tot_s=$(perf script -i "$data" 2>/dev/null | wc -l)
  clr_line=$(grep -m1 'clear_page_erms' "$RAW/${CORPUS}.kprof_${tag}.txt" || echo "  0.00% 0 none")
  printf "%s\t%s\tperiod=%d\treps=%d\tthrottle=%d\twf_samples=%d\ttot_samples=%d\t%s\n" \
    "$CORPUS" "$tag" "$PERIOD" "$REPS" "$thr" "$wf_s" "$tot_s" "$(echo "$clr_line" | tr -s ' ')"
  rm -f "$data"
  if [ "$thr" -ne 0 ]; then
    echo "WARNING: THROTTLE=$thr on $CORPUS $tag!" >&2
  fi
}

rec_one on on
case "$CORPUS" in
  raddbg|sqlite|stdio_med|lua|musl)
    rec_one off off
    ;;
esac
