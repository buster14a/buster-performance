#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/census-5285-nvme"
LOCK="$BASE/scripts/run_locked.sh"
CLANG=$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang | head -n 1)

# 1. Build nvme_floor_probe
"$LOCK" "build_nvme_floor_probe" timeout -k 5 60 \
  "$CLANG" -O2 -Wall -Wextra -Werror -pthread "$BASE/tools/nvme_floor_probe.c" -o "$BASE/bin/nvme_floor_probe"

# 2. Complete reps 10 and 11 of Part A cleanly (1 hold per rep, exact same protocol as reps 1..9)
EVICT="$BASE/bin/evict_verify"
RUN="$BASE/bin/wf_prefetch_run"
WFCC="$BASE/bin/buster-wf-cc"
EXEC_REP="$BASE/scripts/exec_one_rep.sh"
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
  -I"$PRIV_MUSL/libc/musl/arch/x86_64" -I"$PRIV_MUSL/libc/musl/arch/generic"
  -I"$PRIV_MUSL/musl-generated/obj/src/internal" -I"$PRIV_MUSL/libc/musl/src/include"
  -I"$PRIV_MUSL/libc/musl/src/internal" -I"$PRIV_MUSL/musl-generated/obj/include"
  -I"$PRIV_MUSL/libc/musl/include" -c "${MUSL_PRIV_FILES[@]}"
)

verify_out() {
  local corpus="$1"
  if [ "$corpus" = "raddbg" ]; then
    local got=$(sha256sum "$SHM/out_raddbg/raddbg.o" | awk '{print $1}')
    [ "$got" = "$REF_RAD_SHA" ] || exit 10
    echo "SHA256_VERIFY corpus=raddbg ok=1 sha256=$got"
  else
    local got=$(python3 -c '
import hashlib, os, sys
d = sys.argv[1]; h = hashlib.sha256()
fs = sorted(f for f in os.listdir(d) if f.endswith(".o"))
assert len(fs) == 1336
for f in fs:
    b = open(os.path.join(d, f), "rb").read()
    h.update(f.encode() + b"\0" + hashlib.sha256(b).digest())
print(h.hexdigest())
' "$SHM/out_musl")
    [ "$got" = "$REF_MUSL_SHA" ] || exit 10
    echo "SHA256_VERIFY corpus=musl ok=1 sha256=$got"
  fi
}

for r in 10 11; do
  "$LOCK" "raddbg_warm_stock_r${r}" timeout -k 5 60 "$EXEC_REP" "$EVICT" "$RUN" "$WFCC" "$BASE/trees/raddbg_files.list" warm 2 "$RAW/perf/raddbg__warm_stock__rep${r}.json" stock "$SHM/out_raddbg" 0 "${RAD_FLAGS[@]}" > "$RAW/runs/raddbg__warm_stock__rep${r}.txt"
  verify_out raddbg >> "$RAW/runs/raddbg__warm_stock__rep${r}.txt"

  "$LOCK" "raddbg_cold_stock_r${r}" timeout -k 5 60 "$EXEC_REP" "$EVICT" "$RUN" "$WFCC" "$BASE/trees/raddbg_files.list" cold 2 "$RAW/perf/raddbg__cold_stock__rep${r}.json" stock "$SHM/out_raddbg" 0 "${RAD_FLAGS[@]}" > "$RAW/runs/raddbg__cold_stock__rep${r}.txt"
  verify_out raddbg >> "$RAW/runs/raddbg__cold_stock__rep${r}.txt"

  "$LOCK" "musl_warm_stock_r${r}" timeout -k 5 60 "$EXEC_REP" "$EVICT" "$RUN" "$WFCC" "$BASE/trees/musl_files.list" warm 2 "$RAW/perf/musl__warm_stock__rep${r}.json" stock "$SHM/out_musl" 0 "${MUSL_FLAGS[@]}" > "$RAW/runs/musl__warm_stock__rep${r}.txt"
  verify_out musl >> "$RAW/runs/musl__warm_stock__rep${r}.txt"

  "$LOCK" "musl_cold_stock_r${r}" timeout -k 5 60 "$EXEC_REP" "$EVICT" "$RUN" "$WFCC" "$BASE/trees/musl_files.list" cold 2 "$RAW/perf/musl__cold_stock__rep${r}.json" stock "$SHM/out_musl" 0 "${MUSL_FLAGS[@]}" > "$RAW/runs/musl__cold_stock__rep${r}.txt"
  verify_out musl >> "$RAW/runs/musl__cold_stock__rep${r}.txt"
  echo "Part A rep $r/11 done"
done

# 3. Run Part B probes (NVMe floor, warm gate micro, bare buster-wf-cc control)
bash "$BASE/scripts/run_census_partB.sh" probes 11

# 4. Summarize Part A (all 11 reps!)
python3 "$BASE/scripts/summarize_census.py" "$BASE" "$BASE/raw/summary_partA"
echo "FINISH_A_AND_PROBES_DONE"
