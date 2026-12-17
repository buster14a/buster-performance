#!/usr/bin/env bash
set -euo pipefail

PHASE="${1:-all}"
REPS="${2:-11}"

BASE="$HOME/buster-fast-bench/census-5285-nvme"
LOCK="$BASE/scripts/run_locked.sh"
WFCC="$BASE/bin/buster-wf-cc"
EVICT="$BASE/bin/evict_verify"
RUN="$BASE/bin/wf_prefetch_run"
GATE="$BASE/bin/warm_gate_bench"
SHM="/dev/shm/census-5285"
PRIV_RAD="$BASE/trees/raddbg"
PRIV_MUSL="$BASE/trees/musl"
RAW="$BASE/raw"
mkdir -p "$RAW/perf" "$RAW/runs" "$RAW/micro" "$SHM/out_raddbg" "$SHM/out_musl"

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

REF_RAD_SHA=$(sha256sum "$SHM/ref_priv/raddbg/raddbg.o" | awk '{print $1}')
REF_MUSL_SHA=$(cat "$BASE/deps/ref_musl_priv.sha256")

RAD_G1=$(sed -n '1p' "$BASE/trees/raddbg_files.list")
RAD_G4=$(head -n 4 "$BASE/trees/raddbg_files.list" | paste -sd, -)
MUSL_G1=$(sed -n '1p' "$BASE/trees/musl_files.list")
MUSL_G4=$(head -n 4 "$BASE/trees/musl_files.list" | paste -sd, -)

# Create tiny single-rep executor script to avoid quoting bugs with bash -c
EXEC_REP="$BASE/scripts/exec_one_rep.sh"
cat > "$EXEC_REP" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
EVICT="$1"
RUN="$2"
WFCC="$3"
FLIST="$4"
CSTATE="$5"
TCPUS="$6"
PJSON="$7"
RMODE="$8"
CWD="$9"
NEXTRA="${10}"
shift 10
EXTRA=()
for ((i=0; i<NEXTRA; i++)); do
  EXTRA+=("$1")
  shift
done
if [ "$CSTATE" = "warm" ]; then
  "$EVICT" --list "$FLIST" --warm
else
  "$EVICT" --list "$FLIST" --evict
fi
exec taskset -c "$TCPUS" perf stat -j -e cycles:u,cycles:k,major-faults,minor-faults -o "$PJSON" -- \
  "$RUN" --mode "$RMODE" --main-cpu 2 --cwd "$CWD" "${EXTRA[@]}" -- "$WFCC" "$@"
EOF
chmod +x "$EXEC_REP"

verify_out() {
  local corpus="$1"
  if [ "$corpus" = "raddbg" ]; then
    local got
    got=$(sha256sum "$SHM/out_raddbg/raddbg.o" | awk '{print $1}')
    if [ "$got" != "$REF_RAD_SHA" ]; then
      echo "FATAL: raddbg .o SHA-256 mismatch: got=$got ref=$REF_RAD_SHA" >&2
      exit 10
    fi
    echo "SHA256_VERIFY corpus=raddbg ok=1 sha256=$got"
  else
    local got
    got=$(python3 -c '
import hashlib, os, sys
d = sys.argv[1]
h = hashlib.sha256()
fs = sorted(f for f in os.listdir(d) if f.endswith(".o"))
assert len(fs) == 1336, f"expected 1336 .o, got {len(fs)}"
for f in fs:
    b = open(os.path.join(d, f), "rb").read()
    h.update(f.encode() + b"\0" + hashlib.sha256(b).digest())
print(h.hexdigest())
' "$SHM/out_musl")
    if [ "$got" != "$REF_MUSL_SHA" ]; then
      echo "FATAL: musl .o combined SHA-256 mismatch: got=$got ref=$REF_MUSL_SHA" >&2
      exit 10
    fi
    echo "SHA256_VERIFY corpus=musl ok=1 sha256=$got"
  fi
}

run_one_rep() {
  local corpus="$1"
  local variant="$2"
  local rep="$3"
  local cache_state="$4"   # warm | cold | cold_dep
  local task_cpus="$5"     # e.g. 2 or 2-6
  local run_mode="$6"
  shift 6
  local extra_args=("$@")

  local flist cwd
  if [ "$corpus" = "raddbg" ]; then
    flist="$BASE/trees/raddbg_files.list"
    [ "$cache_state" = "cold_dep" ] && flist="$BASE/trees/raddbg_files_plus_dep.list"
    cwd="$SHM/out_raddbg"
  else
    flist="$BASE/trees/musl_files.list"
    [ "$cache_state" = "cold_dep" ] && flist="$BASE/trees/musl_files_plus_dep.list"
    cwd="$SHM/out_musl"
  fi

  local perf_json="$RAW/perf/${corpus}__${variant}__rep${rep}.json"
  local run_log="$RAW/runs/${corpus}__${variant}__rep${rep}.txt"

  if [ "$corpus" = "raddbg" ]; then
    "$LOCK" "${corpus}_${variant}_r${rep}" timeout -k 5 60 \
      "$EXEC_REP" "$EVICT" "$RUN" "$WFCC" "$flist" "$cache_state" "$task_cpus" "$perf_json" "$run_mode" "$cwd" \
      "${#extra_args[@]}" "${extra_args[@]}" "${RAD_FLAGS[@]}" > "$run_log"
  else
    "$LOCK" "${corpus}_${variant}_r${rep}" timeout -k 5 60 \
      "$EXEC_REP" "$EVICT" "$RUN" "$WFCC" "$flist" "$cache_state" "$task_cpus" "$perf_json" "$run_mode" "$cwd" \
      "${#extra_args[@]}" "${extra_args[@]}" "${MUSL_FLAGS[@]}" > "$run_log"
  fi
  verify_out "$corpus" >> "$run_log"
}

run_warmup_outputs() {
  "$LOCK" "warmup_raddbg_out" timeout -k 5 60 "$WFCC" "${RAD_FLAGS[@]}"
  "$LOCK" "warmup_musl_out" bash -c 'cd "$1"; shift; exec timeout -k 5 60 "$@"' _ "$SHM/out_musl" "$WFCC" "${MUSL_FLAGS[@]}"
}

run_phase_partA() {
  echo "=== PHASE partA: Warm vs Cold Stock Baselines ($REPS reps, interleaved) ==="
  run_warmup_outputs
  for ((r=1; r<=REPS; r++)); do
    run_one_rep raddbg warm_stock "$r" warm 2 stock
    run_one_rep raddbg cold_stock "$r" cold 2 stock
    run_one_rep musl   warm_stock "$r" warm 2 stock
    run_one_rep musl   cold_stock "$r" cold 2 stock
    echo "  partA rep $r/$REPS done"
  done
}

run_phase_partB_raddbg() {
  echo "=== PHASE partB_raddbg: Cold NVMe Prefetch Floors ($REPS reps, interleaved) ==="
  local dep="$BASE/deps/raddbg.d"
  for ((r=1; r<=REPS; r++)); do
    run_one_rep raddbg cold_stock_b       "$r" cold     2   stock
    run_one_rep raddbg cold_serial_ra     "$r" cold_dep 2   serial-ra   --depfile "$dep"
    run_one_rep raddbg cold_serial_fadv   "$r" cold_dep 2   serial-fadv --depfile "$dep"
    run_one_rep raddbg cold_thr1_cpu2_ra  "$r" cold_dep 2   thr-ra      --depfile "$dep" --threads 1 --helper-cpus 2
    run_one_rep raddbg cold_thr1_cpu3_ra  "$r" cold_dep 2-3 thr-ra      --depfile "$dep" --threads 1 --helper-cpus 3
    run_one_rep raddbg cold_thr1_cpu3_fadv "$r" cold_dep 2-3 thr-fadv   --depfile "$dep" --threads 1 --helper-cpus 3
    run_one_rep raddbg cold_thr4_ra       "$r" cold_dep 2-6 thr-ra      --depfile "$dep" --threads 4 --helper-cpus 3,4,5,6
    run_one_rep raddbg cold_thr4_fadv     "$r" cold_dep 2-6 thr-fadv    --depfile "$dep" --threads 4 --helper-cpus 3,4,5,6
    echo "  partB_raddbg rep $r/$REPS done"
  done
}

run_phase_partB_musl() {
  echo "=== PHASE partB_musl: Cold NVMe Prefetch Floors ($REPS reps, interleaved) ==="
  local dep="$BASE/deps/musl.d"
  for ((r=1; r<=REPS; r++)); do
    run_one_rep musl cold_stock_b        "$r" cold     2   stock
    run_one_rep musl cold_serial_ra      "$r" cold_dep 2   serial-ra   --depfile "$dep"
    run_one_rep musl cold_serial_fadv    "$r" cold_dep 2   serial-fadv --depfile "$dep"
    run_one_rep musl cold_thr1_cpu2_ra   "$r" cold_dep 2   thr-ra      --depfile "$dep" --threads 1 --helper-cpus 2
    run_one_rep musl cold_thr1_cpu3_ra   "$r" cold_dep 2-3 thr-ra      --depfile "$dep" --threads 1 --helper-cpus 3
    run_one_rep musl cold_thr1_cpu3_fadv "$r" cold_dep 2-3 thr-fadv    --depfile "$dep" --threads 1 --helper-cpus 3
    run_one_rep musl cold_thr4_ra        "$r" cold_dep 2-6 thr-ra      --depfile "$dep" --threads 4 --helper-cpus 3,4,5,6
    echo "  partB_musl rep $r/$REPS done"
  done
}

run_phase_partB_gate() {
  echo "=== PHASE partB_gate: Warm-Cache RWF_NOWAIT / RESOLVE_CACHED Gate Overhead ==="
  # Microbenchmarks (10,000 iters on CPU 2)
  mapfile -t RAD4 < <(head -n 4 "$BASE/trees/raddbg_files.list")
  mapfile -t MUSL4 < <(head -n 4 "$BASE/trees/musl_files.list")
  "$LOCK" "micro_gate_rad_1" timeout -k 5 60 taskset -c 2 "$GATE" --micro 10000 "${RAD4[0]}" > "$RAW/micro/gate_rad_1.txt"
  "$LOCK" "micro_gate_rad_4" timeout -k 5 60 taskset -c 2 "$GATE" --micro 10000 "${RAD4[@]}" > "$RAW/micro/gate_rad_4.txt"
  "$LOCK" "micro_gate_musl_1" timeout -k 5 60 taskset -c 2 "$GATE" --micro 10000 "${MUSL4[0]}" > "$RAW/micro/gate_musl_1.txt"
  "$LOCK" "micro_gate_musl_4" timeout -k 5 60 taskset -c 2 "$GATE" --micro 10000 "${MUSL4[@]}" > "$RAW/micro/gate_musl_4.txt"

  # End-to-end warm interleaved A/B ($REPS reps each)
  for ((r=1; r<=REPS; r++)); do
    run_one_rep raddbg warm_gate_ctrl "$r" warm 2 stock
    run_one_rep raddbg warm_gate_1    "$r" warm 2 gate-1 --gate-files "$RAD_G1"
    run_one_rep raddbg warm_gate_4    "$r" warm 2 gate-4 --gate-files "$RAD_G4"
    run_one_rep musl   warm_gate_ctrl "$r" warm 2 stock
    run_one_rep musl   warm_gate_1    "$r" warm 2 gate-1 --gate-files "$MUSL_G1"
    run_one_rep musl   warm_gate_4    "$r" warm 2 gate-4 --gate-files "$MUSL_G4"
    echo "  partB_gate rep $r/$REPS done"
  done
}

case "$PHASE" in
  partA)        run_phase_partA ;;
  partB_raddbg) run_phase_partB_raddbg ;;
  partB_musl)   run_phase_partB_musl ;;
  partB_gate)   run_phase_partB_gate ;;
  all)
    run_phase_partA
    run_phase_partB_raddbg
    run_phase_partB_musl
    run_phase_partB_gate
    ;;
  *)
    echo "Unknown phase: $PHASE" >&2
    exit 2
    ;;
esac
echo "PHASE $PHASE COMPLETE"
