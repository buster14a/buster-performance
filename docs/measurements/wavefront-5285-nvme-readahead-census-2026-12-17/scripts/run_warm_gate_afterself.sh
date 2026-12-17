#!/usr/bin/env bash
set -euo pipefail
exec 9>&- 2>/dev/null || true
CORPUS="$1"
BASE="$HOME/buster-fast-bench/census-5285-nvme"
WFCC="$BASE/bin/buster-wf-cc"
EVICT="$BASE/bin/evict_verify"
RUN="$BASE/bin/wf_prefetch_run"
SHM="/dev/shm/census-5285"
PRIV_RAD="$BASE/trees/raddbg"
PRIV_MUSL="$BASE/trees/musl"
OUT="$BASE/raw/micro/warm_gate_afterself_${CORPUS}.txt"
: > "$OUT"

if [ "$CORPUS" = "raddbg" ]; then
  FLIST="$BASE/trees/raddbg_files.list"
  CWD="$SHM/out_raddbg"
  G1=$(sed -n "1p" "$FLIST")
  G4=$(head -n 4 "$FLIST" | paste -sd, -)
  ARGS=(
    -c -w -O0 -g -mcx16
    -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
    '-DBUILD_GIT_HASH="5b0d5f6"'
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc
    -I"$PRIV_RAD/raddebugger/src" -I"$PRIV_RAD/raddebugger/local"
    -I"$PRIV_RAD/headers/gui/freetype2" -I"$PRIV_RAD/headers/gui/libpng16"
    -isystem "$PRIV_RAD/headers/gui" -isystem "$PRIV_RAD/headers/clang" -isystem "$PRIV_RAD/headers/system"
    "$PRIV_RAD/raddebugger/src/raddbg/raddbg_main.c"
    -o "$SHM/out_raddbg/raddbg.o"
  )
else
  FLIST="$BASE/trees/musl_files.list"
  CWD="$SHM/out_musl"
  G1=$(sed -n "1p" "$FLIST")
  G4=$(head -n 4 "$FLIST" | paste -sd, -)
  mapfile -t MF < "$BASE/deps/musl_priv_1336.list"
  ARGS=(
    -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    -I"$PRIV_MUSL/libc/musl/arch/x86_64" -I"$PRIV_MUSL/libc/musl/arch/generic"
    -I"$PRIV_MUSL/musl-generated/obj/src/internal" -I"$PRIV_MUSL/libc/musl/src/include"
    -I"$PRIV_MUSL/libc/musl/src/internal" -I"$PRIV_MUSL/musl-generated/obj/include"
    -I"$PRIV_MUSL/libc/musl/include" -c "${MF[@]}"
  )
fi

"$EVICT" --list "$FLIST" --warm >> "$OUT"
# Warmup round
taskset -c 2 "$RUN" --mode stock --main-cpu 2 --cwd "$CWD" -- "$WFCC" "${ARGS[@]}" >/dev/null
for r in $(seq 1 11); do
  for arm in ctrl gate1 gate4; do
    for rep_in in 1 2; do
      if [ "$arm" = "ctrl" ]; then
        line=$(taskset -c 2 "$RUN" --mode stock --main-cpu 2 --cwd "$CWD" -- "$WFCC" "${ARGS[@]}")
      elif [ "$arm" = "gate1" ]; then
        line=$(taskset -c 2 "$RUN" --mode gate-1 --main-cpu 2 --cwd "$CWD" --gate-files "$G1" -- "$WFCC" "${ARGS[@]}")
      else
        line=$(taskset -c 2 "$RUN" --mode gate-4 --main-cpu 2 --cwd "$CWD" --gate-files "$G4" -- "$WFCC" "${ARGS[@]}")
      fi
      echo "round=$r arm=$arm rep_in=$rep_in $line" >> "$OUT"
    done
  done
done
