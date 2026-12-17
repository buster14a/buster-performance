#!/usr/bin/env bash
set -euo pipefail
exec 9>&- 2>/dev/null || true

KIND="$1"
REP="$2"
BASE="$HOME/buster-fast-bench/census-5285-nvme"
WFCC="$BASE/bin/buster-wf-cc"
EVICT="$BASE/bin/evict_verify"
RUN="$BASE/bin/wf_prefetch_run"
SHM="/dev/shm/census-5285"
PRIV_RAD="$BASE/trees/raddbg"
PRIV_MUSL="$BASE/trees/musl"
RAW="$BASE/raw"
REF_RAD_SHA=$(sha256sum "$SHM/ref_priv/raddbg/raddbg.o" | awk '{print $1}')
REF_MUSL_SHA=$(cat "$BASE/deps/ref_musl_priv.sha256")

RAD_FLAGS=(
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

mapfile -t MUSL_PRIV_FILES < "$BASE/deps/musl_priv_1336.list"
MUSL_FLAGS=(
  -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
  -I"$PRIV_MUSL/libc/musl/arch/x86_64"
  -I"$PRIV_MUSL/libc/musl/arch/generic"
  -I"$PRIV_MUSL/musl-generated/obj/src/internal"
  -I"$PRIV_MUSL/libc/musl/src/include"
  -I"$PRIV_MUSL/libc/musl/src/internal"
  -I"$PRIV_MUSL/musl-generated/obj/include"
  -I"$PRIV_MUSL/libc/musl/include"
  -c "${MUSL_PRIV_FILES[@]}"
)

verify_out() {
  local corpus="$1"
  if [ "$corpus" = "raddbg" ]; then
    local got
    got=$(sha256sum "$SHM/out_raddbg/raddbg.o" | awk '{print $1}')
    [ "$got" = "$REF_RAD_SHA" ] || { echo "SHA256 MISMATCH raddbg" >&2; exit 10; }
    echo "SHA256_VERIFY corpus=raddbg ok=1 sha256=$got"
  else
    local got
    got=$(python3 -c '
import hashlib, os, sys
d = sys.argv[1]
h = hashlib.sha256()
fs = sorted(f for f in os.listdir(d) if f.endswith(".o"))
assert len(fs) == 1336
for f in fs:
    b = open(os.path.join(d, f), "rb").read()
    h.update(f.encode() + b"\0" + hashlib.sha256(b).digest())
print(h.hexdigest())
' "$SHM/out_musl")
    [ "$got" = "$REF_MUSL_SHA" ] || { echo "SHA256 MISMATCH musl" >&2; exit 10; }
    echo "SHA256_VERIFY corpus=musl ok=1 sha256=$got"
  fi
}

do_one() {
  local corpus="$1" variant="$2" cstate="$3" tcpus="$4" rmode="$5"
  shift 5
  local flist cwd
  if [ "$corpus" = "raddbg" ]; then
    flist="$BASE/trees/raddbg_files.list"
    [ "$cstate" = "cold_dep" ] && flist="$BASE/trees/raddbg_files_plus_dep.list"
    cwd="$SHM/out_raddbg"
  else
    flist="$BASE/trees/musl_files.list"
    [ "$cstate" = "cold_dep" ] && flist="$BASE/trees/musl_files_plus_dep.list"
    cwd="$SHM/out_musl"
  fi
  local pjson="$RAW/perf/${corpus}__${variant}__rep${REP}.json"
  local rlog="$RAW/runs/${corpus}__${variant}__rep${REP}.txt"
  {
    if [ "$cstate" = "warm" ]; then
      "$EVICT" --list "$flist" --warm
    else
      "$EVICT" --list "$flist" --evict
      sleep 0.05
    fi
    if [ "$corpus" = "raddbg" ]; then
      taskset -c "$tcpus" perf stat -j -e cycles:u,cycles:k,major-faults,minor-faults -o "$pjson" -- \
        "$RUN" --mode "$rmode" --main-cpu 2 --cwd "$cwd" "$@" -- "$WFCC" "${RAD_FLAGS[@]}"
    else
      taskset -c "$tcpus" perf stat -j -e cycles:u,cycles:k,major-faults,minor-faults -o "$pjson" -- \
        "$RUN" --mode "$rmode" --main-cpu 2 --cwd "$cwd" "$@" -- "$WFCC" "${MUSL_FLAGS[@]}"
    fi
    verify_out "$corpus"
  } > "$rlog"
}

RAD_DEP="$BASE/deps/raddbg.d"
MUSL_DEP="$BASE/deps/musl.d"
RAD_G1=$(sed -n '1p' "$BASE/trees/raddbg_files.list")
RAD_G4=$(head -n 4 "$BASE/trees/raddbg_files.list" | paste -sd, -)
MUSL_G1=$(sed -n '1p' "$BASE/trees/musl_files.list")
MUSL_G4=$(head -n 4 "$BASE/trees/musl_files.list" | paste -sd, -)

case "$KIND" in
  partB_raddbg)
    do_one raddbg cold_stock_b        cold     2   stock
    do_one raddbg cold_serial_ra      cold_dep 2   serial-ra   --depfile "$RAD_DEP"
    do_one raddbg cold_serial_fadv    cold_dep 2   serial-fadv --depfile "$RAD_DEP"
    do_one raddbg cold_thr1_cpu2_ra   cold_dep 2   thr-ra      --depfile "$RAD_DEP" --threads 1 --helper-cpus 2
    do_one raddbg cold_thr1_cpu3_ra   cold_dep 2-3 thr-ra      --depfile "$RAD_DEP" --threads 1 --helper-cpus 3
    do_one raddbg cold_thr1_cpu3_fadv cold_dep 2-3 thr-fadv    --depfile "$RAD_DEP" --threads 1 --helper-cpus 3
    do_one raddbg cold_thr4_ra        cold_dep 2-6 thr-ra      --depfile "$RAD_DEP" --threads 4 --helper-cpus 3,4,5,6
    do_one raddbg cold_thr4_fadv      cold_dep 2-6 thr-fadv    --depfile "$RAD_DEP" --threads 4 --helper-cpus 3,4,5,6
    ;;
  partB_musl)
    do_one musl   cold_stock_b        cold     2   stock
    do_one musl   cold_serial_ra      cold_dep 2   serial-ra   --depfile "$MUSL_DEP"
    do_one musl   cold_serial_fadv    cold_dep 2   serial-fadv --depfile "$MUSL_DEP"
    do_one musl   cold_thr1_cpu2_ra   cold_dep 2   thr-ra      --depfile "$MUSL_DEP" --threads 1 --helper-cpus 2
    do_one musl   cold_thr1_cpu3_ra   cold_dep 2-3 thr-ra      --depfile "$MUSL_DEP" --threads 1 --helper-cpus 3
    do_one musl   cold_thr1_cpu3_fadv cold_dep 2-3 thr-fadv    --depfile "$MUSL_DEP" --threads 1 --helper-cpus 3
    do_one musl   cold_thr4_ra        cold_dep 2-6 thr-ra      --depfile "$MUSL_DEP" --threads 4 --helper-cpus 3,4,5,6
    ;;
  partB_gate)
    do_one raddbg warm_gate_ctrl      warm     2   stock
    do_one raddbg warm_gate_1         warm     2   gate-1      --gate-files "$RAD_G1"
    do_one raddbg warm_gate_4         warm     2   gate-4      --gate-files "$RAD_G4"
    do_one musl   warm_gate_ctrl      warm     2   stock
    do_one musl   warm_gate_1         warm     2   gate-1      --gate-files "$MUSL_G1"
    do_one musl   warm_gate_4         warm     2   gate-4      --gate-files "$MUSL_G4"
    ;;
esac
