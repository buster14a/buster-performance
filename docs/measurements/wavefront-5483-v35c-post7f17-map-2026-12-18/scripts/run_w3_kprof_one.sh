#!/usr/bin/env bash
set -euo pipefail
CORPUS="$1"
WORK="$HOME/buster-fast-bench/census-5483-v35c-post7f17-map"
BIN="$WORK/bin"
RAW="$WORK/raw/w3_kprof"
mkdir -p "$RAW"

CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
mapfile -t LUA_FILES < "$WORK/corpora/lua33.list"
mapfile -t MUSL_FILES < "$WORK/corpora/musl1336.list"
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)

TMP="/dev/shm/v35c_w3_${CORPUS}_$$"
mkdir -p "$TMP/lua" "$TMP/musl"
trap 'rm -rf "$TMP"' EXIT
printf '#include <stdio.h>\nint main(void){printf("hi\\n");return 0;}\n' > "$TMP/hello.c"

RUNDIR="$TMP"
DO_KREC_OFF=0
case "$CORPUS" in
  sqlite3)   ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/out.o"); STAT_REPS=11; KREC_REPS=120; DO_KREC_OFF=1 ;;
  shell)     ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$TMP/out.o"); STAT_REPS=11; KREC_REPS=150 ;;
  raddbg)    ARGS=("${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/out.o"); STAT_REPS=7; KREC_REPS=30; DO_KREC_OFF=1 ;;
  radbin)    ARGS=("${RADF[@]}" "$RAD/src/radbin/radbin_main.c" -o "$TMP/out.o"); STAT_REPS=9; KREC_REPS=70 ;;
  lnk)       ARGS=("${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/out.o"); STAT_REPS=9; KREC_REPS=60 ;;
  lua33)     ARGS=("${LUAF[@]}" "${LUA_FILES[@]}"); RUNDIR="$TMP/lua"; STAT_REPS=11; KREC_REPS=120; DO_KREC_OFF=1 ;;
  musl1336)  ARGS=("${MUSLF[@]}" "${MUSL_FILES[@]}"); RUNDIR="$TMP/musl"; STAT_REPS=7; KREC_REPS=30; DO_KREC_OFF=1 ;;
  stdio_med) ARGS=(-O0 -c "$TMP/hello.c" -o "$TMP/out.o"); STAT_REPS=25; KREC_REPS=600; DO_KREC_OFF=1 ;;
  *) echo "Unknown corpus: $CORPUS" >&2; exit 2 ;;
esac

CMDFILE="$TMP/cmd.txt"
{ echo "@dir=$RUNDIR"; echo "$BIN/buster-wf-cc-g"; printf '%s\n' "${ARGS[@]}"; } > "$CMDFILE"

{
  echo "=== W3 $CORPUS PRE-RUN $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "$RAW/${CORPUS}_load.txt"

# 1. THP=off wall + perf stat -j (100.00% running share checked!)
(cd "$RUNDIR" && taskset -c 2 "$BIN/thpoff" "$BIN/buster-wf-cc-g" "${ARGS[@]}")
PARRUN_THP=off taskset -c 15 "$BIN/parrun" "$STAT_REPS" 2 "$CMDFILE" > "$RAW/${CORPUS}_wall_off.txt"
(cd "$RUNDIR" && taskset -c 2 perf stat -j -r "$STAT_REPS" -e cycles:u,cycles:k,minor-faults,major-faults -o "$RAW/${CORPUS}_stat_off.json" -- "$BIN/thpoff" "$BIN/buster-wf-cc-g" "${ARGS[@]}")

python3 - "$RAW/${CORPUS}_stat_off.json" <<'PY'
import json, sys
for line in open(sys.argv[1]):
    line = line.strip()
    if not line: continue
    o = json.loads(line)
    if "pcnt-running" in o and float(o["pcnt-running"]) != 100.0:
        print(f"MUX_FAIL {sys.argv[1]}: {o}", file=sys.stderr)
        sys.exit(1)
PY

# 2. perf record -e cycles:k -c 100003 -g --call-graph fp (strict THROTTLE=0!)
krec() {
  local thp="$1"
  local tag="$2"
  local per=100003
  local df="$TMP/krec_${tag}.data"
  local attempt=1
  while true; do
    PARRUN_THP="$thp" taskset -c 15 perf record -q -e cycles:k -c "$per" -g --call-graph fp -o "$df" -- "$BIN/parrun" "$KREC_REPS" 2 "$CMDFILE" >/dev/null 2>&1
    local thr
    thr=$(perf report -D -i "$df" 2>/dev/null | grep -c 'PERF_RECORD_THROTTLE' || true)
    if [[ "$thr" -eq 0 ]]; then
      break
    fi
    echo "RETRY_KREC $CORPUS/$tag: period=$per had throttle=$thr" >&2
    if [[ "$attempt" -ge 3 ]]; then
      echo "FATAL: $CORPUS/$tag still throttled ($thr)" >&2
      exit 1
    fi
    per=$((per * 2 + 1))
    attempt=$((attempt + 1))
  done
  local wf_s
  wf_s=$(perf script -i "$df" --comm buster-wf-cc-g -F ip 2>/dev/null | wc -l)
  perf report -i "$df" --stdio --comm buster-wf-cc-g --percentage relative --no-children -n --percent-limit 0.1 > "$RAW/${CORPUS}_kprof_${tag}.txt" 2>/dev/null
  perf report -i "$df" --stdio --comm buster-wf-cc-g --percentage relative --call-graph folded,0.2 -n --percent-limit 0.2 > "$RAW/${CORPUS}_kcall_${tag}.txt" 2>/dev/null
  printf "%s\t%s\treps=%d\tperiod=%d\tthrottle=0\twf_samples=%d\n" "$CORPUS" "$tag" "$KREC_REPS" "$per" "$wf_s" | tee -a "$RAW/kprof_throttle.tsv"
  rm -f "$df"
}

krec on on
if [[ "$DO_KREC_OFF" -eq 1 ]]; then
  krec off off
fi

{
  echo "=== W3 $CORPUS POST-RUN $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$RAW/${CORPUS}_load.txt"
echo "DONE_W3_KPROF_$CORPUS"
