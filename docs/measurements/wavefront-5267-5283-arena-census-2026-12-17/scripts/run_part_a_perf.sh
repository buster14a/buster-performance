#!/usr/bin/env bash
set -euo pipefail

CORPUS="$1"
WORK=~/buster-fast-bench/census-5267-5283
CC="$WORK/bin/buster-wf-cc"
THPOFF="$WORK/bin/thpoff"
PARRUN="$WORK/bin/parrun"
RAW="$WORK/raw/perf_a"
mkdir -p "$RAW"

OUT=/dev/shm/wf_perfa_${CORPUS}_$$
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
STAT_REPS=15
REC_REPS=10
REC_PERIOD=5003
case "$CORPUS" in
  sqlite)    ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$OUT/o.o"); REC_REPS=15; REC_PERIOD=5003 ;;
  shell)     ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$OUT/o.o"); REC_REPS=20; REC_PERIOD=5003 ;;
  raddbg)    ARGS=("${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$OUT/o.o"); REC_REPS=6; REC_PERIOD=10007 ;;
  radbin)    ARGS=("${RADF[@]}" "$RAD/src/radbin/radbin_main.c" -o "$OUT/o.o"); REC_REPS=12; REC_PERIOD=5003 ;;
  lnk)       ARGS=("${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$OUT/o.o"); REC_REPS=10; REC_PERIOD=5003 ;;
  lua)       ARGS=("${LUAF[@]}" "${LUA_FILES[@]}"); RUNDIR="$OUT/lua"; mkdir -p "$RUNDIR"; REC_REPS=15; REC_PERIOD=5003 ;;
  musl)      ARGS=("${MUSLF[@]}" "${MUSL_FILES[@]}"); RUNDIR="$OUT/musl"; mkdir -p "$RUNDIR"; REC_REPS=6; REC_PERIOD=10007 ;;
  stdio_med) ARGS=(-O0 -c "$OUT/hello.c" -o "$OUT/o.o"); STAT_REPS=50; REC_REPS=120; REC_PERIOD=2003 ;;
  *) echo "Unknown corpus: $CORPUS" >&2; exit 2 ;;
esac

LOG="$RAW/${CORPUS}.log"
{
  echo "=== CORPUS=$CORPUS START $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  echo "loadavg_before: $(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
} > "$LOG"

# Build parrun cmdfile (1 child pinned to CPU 2)
CMDFILE="$OUT/cmd.txt"
{ echo "@dir=$RUNDIR"; echo "$CC"; printf '%s\n' "${ARGS[@]}"; } > "$CMDFILE"

# Warmup
(cd "$RUNDIR" && taskset -c 2 "$CC" "${ARGS[@]}")

# 1. Stock THP=on perf stat (direct invocation, 100.00% running share check)
(cd "$RUNDIR" && taskset -c 2 perf stat -x, -r "$STAT_REPS" -e cycles:u,cycles:k,minor-faults,major-faults -o "$RAW/${CORPUS}.stat_on.csv" -- "$CC" "${ARGS[@]}")
# Also wall time via parrun (N=1, CPU 2, median of STAT_REPS)
PARRUN_THP=on taskset -c 15 "$PARRUN" "$STAT_REPS" 2 "$CMDFILE" > "$RAW/${CORPUS}.wall_on.txt"

# 2. Stock THP=off perf stat + wall time
(cd "$RUNDIR" && taskset -c 2 perf stat -x, -r "$STAT_REPS" -e cycles:u,cycles:k,minor-faults,major-faults -o "$RAW/${CORPUS}.stat_off.csv" -- "$THPOFF" "$CC" "${ARGS[@]}")
PARRUN_THP=off taskset -c 15 "$PARRUN" "$STAT_REPS" 2 "$CMDFILE" > "$RAW/${CORPUS}.wall_off.txt"

# 3. Extra dTLB pass on stdio_med for #5349
if [ "$CORPUS" = "stdio_med" ]; then
  (cd "$RUNDIR" && taskset -c 2 perf stat -x, -r 50 -e cycles:u,cycles:k,dTLB-load-misses:u,dTLB-store-misses:u -o "$RAW/${CORPUS}.dtlb_on.csv" -- "$CC" "${ARGS[@]}")
fi

# 4. perf record -e cycles:k (THP=on) via parrun (N=1, CPU 2), filtered strictly to --comm buster-wf-cc
PARRUN_THP=on taskset -c 15 perf record -e cycles:k -c "$REC_PERIOD" -g --call-graph fp -o "$OUT/rec_on.data" -- "$PARRUN" "$REC_REPS" 2 "$CMDFILE" >/dev/null 2>>"$LOG"
perf report -i "$OUT/rec_on.data" --stdio --comm buster-wf-cc --no-children -n --percent-limit 0.1 > "$RAW/${CORPUS}.kprof_on.txt" 2>>"$LOG"
perf report -i "$OUT/rec_on.data" --stdio --comm buster-wf-cc --call-graph folded,0.5 -n --percent-limit 0.5 > "$RAW/${CORPUS}.kcall_on.txt" 2>>"$LOG"
rm -f "$OUT/rec_on.data"

# 5. perf record -e cycles:k (THP=off) on key corpora (raddbg, sqlite, stdio_med, lua, musl)
case "$CORPUS" in
  raddbg|sqlite|stdio_med|lua|musl)
    PARRUN_THP=off taskset -c 15 perf record -e cycles:k -c "$REC_PERIOD" -o "$OUT/rec_off.data" -- "$PARRUN" "$REC_REPS" 2 "$CMDFILE" >/dev/null 2>>"$LOG"
    perf report -i "$OUT/rec_off.data" --stdio --comm buster-wf-cc --no-children -n --percent-limit 0.1 > "$RAW/${CORPUS}.kprof_off.txt" 2>>"$LOG"
    rm -f "$OUT/rec_off.data"
    ;;
esac

# Verify 100.00% running share on every perf stat CSV (with -r N, $4 is stddev%, $5 is runtime ns, $6 is running%)
for csv in "$RAW/${CORPUS}.stat_on.csv" "$RAW/${CORPUS}.stat_off.csv"; do
  awk -F, 'NF>=6 && $1 ~ /^[0-9]/ { if ($6 != "100.00") { printf("MUX_FAIL %s: %s\n", FILENAME, $0) > "/dev/stderr"; exit 1 } }' "$csv"
done

{
  echo "loadavg_after: $(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
  echo "=== CORPUS=$CORPUS DONE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
} >> "$LOG"

echo "OK $CORPUS: $(cat "$RAW/${CORPUS}.wall_on.txt") | $(cat "$RAW/${CORPUS}.wall_off.txt")"
