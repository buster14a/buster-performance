#!/usr/bin/env bash
set -euo pipefail

BENCH="$1" # musl, lua, sqlite8
WORK=~/buster-fast-bench/census-5267-5283
CC="$WORK/bin/buster-wf-cc"
PARRUN="$WORK/bin/parrun"
RAW="$WORK/raw/part_b_real"
mkdir -p "$RAW"

OUT=/dev/shm/wf_partb_real_${BENCH}_$$
rm -rf "$OUT"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT

CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
mapfile -t LUA_FILES < ~/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list
mapfile -t MUSL_FILES < ~/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)
SQLF=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c")

LOG="$RAW/${BENCH}.log"
{
  echo "=== PART B REAL 8-CORE BENCH=$BENCH START $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  echo "loadavg_before: $(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
} > "$LOG"

N=8
REPS=11
CMDS=()
if [ "$BENCH" = "musl" ] || [ "$BENCH" = "lua" ]; then
  if [ "$BENCH" = "musl" ]; then
    FILES=("${MUSL_FILES[@]}")
    FLAGS=("${MUSLF[@]}")
    REC_REPS=15
  else
    FILES=("${LUA_FILES[@]}")
    FLAGS=("${LUAF[@]}")
    REC_REPS=30
  fi
  TOTAL=${#FILES[@]}
  for ((i=0; i<N; i++)); do
    mkdir -p "$OUT/d$i"
    { echo "@dir=$OUT/d$i"; echo "$CC"; printf '%s\n' "${FLAGS[@]}"; } > "$OUT/c$i"
    CMDS+=("$OUT/c$i")
  done
  for ((k=0; k<TOTAL; k++)); do
    i=$((k * N / TOTAL))
    echo "${FILES[$k]}" >> "$OUT/c$i"
  done
  # Also single-process reference dir for parity check
  mkdir -p "$OUT/d_ref"
  (cd "$OUT/d_ref" && taskset -c 2 "$CC" "${FLAGS[@]}" "${FILES[@]}")
  REF_SHA=$(cd "$OUT/d_ref" && sha256sum *.o | sort -k2 | sha256sum | awk '{print $1}')
elif [ "$BENCH" = "sqlite8" ]; then
  REC_REPS=15
  for ((i=0; i<N; i++)); do
    mkdir -p "$OUT/d$i"
    { echo "@dir=$OUT/d$i"; echo "$CC"; printf '%s\n' "${SQLF[@]}"; echo "-o"; echo "$OUT/d$i/o.o"; } > "$OUT/c$i"
    CMDS+=("$OUT/c$i")
  done
  mkdir -p "$OUT/d_ref"
  (cd "$OUT/d_ref" && taskset -c 2 "$CC" "${SQLF[@]}" -o "$OUT/d_ref/o.o")
  REF_SHA=$(sha256sum "$OUT/d_ref/o.o" | awk '{print $1}')
else
  echo "Unknown bench: $BENCH" >&2; exit 2
fi

for thp in on off; do
  # 1. Timed + perf stat (1 warmup + REPS timed = REPS+1 total runs; parrun prints median wall of REPS)
  PARRUN_THP="$thp" taskset -c 15 perf stat -x, -e cycles:u,cycles:k,minor-faults,major-faults -o "$RAW/${BENCH}.8core.${thp}.stat.csv" -- "$PARRUN" "$REPS" 0 "${CMDS[@]}" > "$RAW/${BENCH}.8core.${thp}.wall.txt"
  # Verify 100.00% running share (no -r here, so $5 is running%)
  awk -F, 'NF>=5 && $1 ~ /^[0-9]/ { if ($5 != "100.00") { printf("MUX_FAIL %s: %s\n", FILENAME, $0) > "/dev/stderr"; exit 1 } }' "$RAW/${BENCH}.8core.${thp}.stat.csv"

  # Verify SHA-256 parity of 8-core outputs vs 1-process stock reference
  if [ "$BENCH" = "sqlite8" ]; then
    PAR_OK="PASS"
    for ((i=0; i<N; i++)); do
      S=$(sha256sum "$OUT/d$i/o.o" | awk '{print $1}')
      if [ "$S" != "$REF_SHA" ]; then PAR_OK="FAIL"; fi
    done
    echo "parity_${thp}: ref=$REF_SHA status=$PAR_OK" >> "$LOG"
    [ "$PAR_OK" = "PASS" ] || exit 1
  else
    PAR_SHA=$(for ((i=0; i<N; i++)); do (cd "$OUT/d$i" && sha256sum *.o); done | sort -k2 | sha256sum | awk '{print $1}')
    echo "parity_${thp}: ref=$REF_SHA par=$PAR_SHA status=$([ "$REF_SHA" = "$PAR_SHA" ] && echo PASS || echo FAIL)" >> "$LOG"
    [ "$REF_SHA" = "$PAR_SHA" ] || exit 1
  fi

  # 2. Unthrottled perf record -e cycles:k -c 200003 following children (8 cores)
  DATA="$OUT/rec_${thp}.data"
  PARRUN_THP="$thp" taskset -c 15 perf record -q -e cycles:k -c 200003 -g --call-graph fp -o "$DATA" -- "$PARRUN" "$REC_REPS" 0 "${CMDS[@]}" >/dev/null
  THR=$(perf report -D -i "$DATA" 2>/dev/null | grep -c 'PERF_RECORD_THROTTLE' || true)
  perf report -i "$DATA" --stdio --comm buster-wf-cc --percentage relative --no-children -n --percent-limit 0.2 > "$RAW/${BENCH}.8core.${thp}.kprof.txt" 2>/dev/null
  perf report -i "$DATA" --stdio --comm buster-wf-cc --percentage relative --call-graph folded,0.5 -n --percent-limit 0.5 > "$RAW/${BENCH}.8core.${thp}.kcall.txt" 2>/dev/null
  WFS=$(perf script -i "$DATA" --comm buster-wf-cc 2>/dev/null | grep -c '^buster-wf-cc' || true)
  CLR=$(grep -m1 'clear_page_erms' "$RAW/${BENCH}.8core.${thp}.kprof.txt" || echo "  0.00% 0 none")
  rm -f "$DATA"
  echo "kprof_${thp}: throttle=$THR wf_samples=$WFS clear_page=$(echo "$CLR" | tr -s ' ')" >> "$LOG"
  echo "$BENCH 8core thp=$thp | $(cat "$RAW/${BENCH}.8core.${thp}.wall.txt") | thr=$THR wf_s=$WFS | $(echo "$CLR" | tr -s ' ')"
done

{
  echo "loadavg_after: $(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
  echo "=== PART B REAL 8-CORE BENCH=$BENCH DONE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
} >> "$LOG"
