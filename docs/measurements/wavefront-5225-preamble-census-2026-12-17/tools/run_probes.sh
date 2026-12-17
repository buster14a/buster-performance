#!/usr/bin/env bash
# Build and run zero-perturbation probes for #5225, #5216, #5272, #5273 on benchpress.
# Holds exclusive.sh PER INDIVIDUAL COMMAND and verifies 100% SHA-256 .o byte-identity vs stock.
set -euo pipefail
BASE="/home/david/buster-fast-bench/census-5225-preamble"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
CLANG="/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
RUN="$BASE/tools/run_locked.sh"
LOG="$BASE/out/hygiene_probes.log"
SHM="/dev/shm/census-5225-probes"

MUSL_FLAGS="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$CORP/libc/musl/arch/x86_64 -I$CORP/libc/musl/arch/generic -I$CORP/musl-generated/obj/src/internal -I$CORP/libc/musl/src/include -I$CORP/libc/musl/src/internal -I$CORP/musl-generated/obj/include -I$CORP/libc/musl/include -c"
LUA_FLAGS="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c"
CTEST_FLAGS="-w -c"

PHASE="${1:-all}"

if [ "$PHASE" = "build" ] || [ "$PHASE" = "all" ]; then
  python3 "$BASE/tools/apply_probe_preamble.py" "$BASE/src" "$BASE/src-probe-preamble" "$BASE/tools/probe_preamble.h"
  python3 "$BASE/tools/apply_probe_hdr_replay.py" "$BASE/src" "$BASE/src-probe-hdr" "$BASE/tools/probe_hdr_replay.h"

  # Build without -Wl,-e,wf_cc_start so glibc stdio/getenv works normally while keeping identical AVX-512 codegen & memmove
  $RUN build-probe-preamble "$LOG" \
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -I"$BASE/src-probe-preamble/src" "$BASE/src-probe-preamble/tools/wavefront/wf_cc.c" \
    -o "$BASE/build/probe-preamble-wf-cc"

  $RUN build-probe-hdr "$LOG" \
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -I"$BASE/src-probe-hdr/src" "$BASE/src-probe-hdr/tools/wavefront/wf_cc.c" \
    -o "$BASE/build/probe-hdr-wf-cc"

  $RUN build-prefix-sim "$LOG" \
    "$CLANG" -O2 -Wall -Wextra -Werror \
    "$BASE/tools/prefix_tree_sim.c" -o "$BASE/build/prefix_tree_sim"

  echo "BUILD_PROBES_OK"
fi

if [ "$PHASE" = "preamble" ] || [ "$PHASE" = "all" ]; then
  BIN="$BASE/build/probe-preamble-wf-cc"
  rm -rf "$SHM/pre_musl" "$SHM/pre_lua" "$SHM/pre_ctest" "$SHM/pre_musl_np" "$SHM/pre_lua_np" "$SHM/pre_ctest_np"
  mkdir -p "$SHM/pre_musl" "$SHM/pre_lua" "$SHM/pre_ctest" "$SHM/pre_musl_np" "$SHM/pre_lua_np" "$SHM/pre_ctest_np"
  mkdir -p "$BASE/out/pre_musl" "$BASE/out/pre_lua" "$BASE/out/pre_ctest" "$BASE/out/pre_musl_np" "$BASE/out/pre_lua_np" "$BASE/out/pre_ctest_np"

  # Warmup 1 untimed pass then measure cleanly per corpus (pooled + nopool), verifying 100% SHA-256 .o identity!
  $RUN probe-pre-musl-pooled "$LOG" bash -c "cd '$SHM/pre_musl' && PROBE_PRE_DIR='$BASE/out/pre_musl' taskset -c 2 '$BIN' $MUSL_FLAGS \$(cat '$BASE/corpora/musl1336.list')"
  $RUN probe-pre-musl-nopool "$LOG" bash -c "cd '$SHM/pre_musl_np' && PROBE_PRE_DIR='$BASE/out/pre_musl_np' taskset -c 2 '$BIN' --no-preamble-pool $MUSL_FLAGS \$(cat '$BASE/corpora/musl1336.list')"
  $RUN probe-pre-lua-pooled "$LOG" bash -c "cd '$SHM/pre_lua' && PROBE_PRE_DIR='$BASE/out/pre_lua' taskset -c 2 '$BIN' $LUA_FLAGS \$(cat '$BASE/corpora/lua33.list')"
  $RUN probe-pre-lua-nopool "$LOG" bash -c "cd '$SHM/pre_lua_np' && PROBE_PRE_DIR='$BASE/out/pre_lua_np' taskset -c 2 '$BIN' --no-preamble-pool $LUA_FLAGS \$(cat '$BASE/corpora/lua33.list')"
  $RUN probe-pre-ctest-pooled "$LOG" bash -c "cd '$SHM/pre_ctest' && PROBE_PRE_DIR='$BASE/out/pre_ctest' taskset -c 2 '$BIN' $CTEST_FLAGS \$(cat '$BASE/corpora/ctest220.list')"
  $RUN probe-pre-ctest-nopool "$LOG" bash -c "cd '$SHM/pre_ctest_np' && PROBE_PRE_DIR='$BASE/out/pre_ctest_np' taskset -c 2 '$BIN' --no-preamble-pool $CTEST_FLAGS \$(cat '$BASE/corpora/ctest220.list')"

  (cd "$SHM/pre_musl"    && sha256sum -c --quiet "$BASE/out/stock_sha256_musl.txt")
  (cd "$SHM/pre_musl_np" && sha256sum -c --quiet "$BASE/out/stock_sha256_musl.txt")
  (cd "$SHM/pre_lua"     && sha256sum -c --quiet "$BASE/out/stock_sha256_lua.txt")
  (cd "$SHM/pre_lua_np"  && sha256sum -c --quiet "$BASE/out/stock_sha256_lua.txt")
  (cd "$SHM/pre_ctest"   && sha256sum -c --quiet "$BASE/out/stock_sha256_ctest.txt")
  (cd "$SHM/pre_ctest_np" && sha256sum -c --quiet "$BASE/out/stock_sha256_ctest.txt")
  echo "PROBE_PREAMBLE_SHA256=100%_IDENTICAL"
fi

if [ "$PHASE" = "pmu" ] || [ "$PHASE" = "all" ]; then
  BIN="$BASE/build/probe-preamble-wf-cc"
  mkdir -p "$SHM/pmu_musl" "$SHM/pmu_lua" "$BASE/out/pmu_musl" "$BASE/out/pmu_lua"
  for mode in reset_l1 reset_l2 restore_l1 restore_l2; do
    $RUN "probe-pmu-musl-$mode" "$LOG" bash -c "cd '$SHM/pmu_musl' && PROBE_PRE_DIR='$BASE/out/pmu_musl' PROBE_PMU_MODE='$mode' taskset -c 2 '$BIN' $MUSL_FLAGS \$(cat '$BASE/corpora/musl1336.list')"
    $RUN "probe-pmu-lua-$mode"  "$LOG" bash -c "cd '$SHM/pmu_lua'  && PROBE_PRE_DIR='$BASE/out/pmu_lua'  PROBE_PMU_MODE='$mode' taskset -c 2 '$BIN' $LUA_FLAGS  \$(cat '$BASE/corpora/lua33.list')"
  done
  (cd "$SHM/pmu_musl" && sha256sum -c --quiet "$BASE/out/stock_sha256_musl.txt")
  (cd "$SHM/pmu_lua"  && sha256sum -c --quiet "$BASE/out/stock_sha256_lua.txt")
  echo "PROBE_PMU_SHA256=100%_IDENTICAL"
fi

if [ "$PHASE" = "hdr" ] || [ "$PHASE" = "all" ]; then
  BIN="$BASE/build/probe-hdr-wf-cc"
  rm -rf "$SHM/hdr_musl" "$SHM/hdr_musl_shuf" "$SHM/hdr_lua" "$SHM/hdr_lua_shuf" "$SHM/hdr_ctest" "$SHM/hdr_single"
  mkdir -p "$SHM/hdr_musl" "$SHM/hdr_musl_shuf" "$SHM/hdr_lua" "$SHM/hdr_lua_shuf" "$SHM/hdr_ctest" "$SHM/hdr_single"
  mkdir -p "$BASE/out/hdr_musl" "$BASE/out/hdr_musl_shuf" "$BASE/out/hdr_lua" "$BASE/out/hdr_lua_shuf" "$BASE/out/hdr_ctest" "$BASE/out/hdr_single_sqlite" "$BASE/out/hdr_single_lvm"

  # Deterministic shuffled lists to verify #5272 overlap invariant in shuffled order too!
  python3 -c 'import random, sys; lines=open(sys.argv[1]).readlines(); random.Random(20261217).shuffle(lines); open(sys.argv[2],"w").writelines(lines)' "$BASE/corpora/musl1336.list" "$BASE/corpora/musl1336_shuf.list"
  python3 -c 'import random, sys; lines=open(sys.argv[1]).readlines(); random.Random(20261217).shuffle(lines); open(sys.argv[2],"w").writelines(lines)' "$BASE/corpora/lua33.list" "$BASE/corpora/lua33_shuf.list"

  $RUN probe-hdr-musl "$LOG" bash -c "cd '$SHM/hdr_musl' && PROBE_HDR_DIR='$BASE/out/hdr_musl' taskset -c 2 '$BIN' $MUSL_FLAGS \$(cat '$BASE/corpora/musl1336.list')"
  $RUN probe-hdr-musl-shuf "$LOG" bash -c "cd '$SHM/hdr_musl_shuf' && PROBE_HDR_DIR='$BASE/out/hdr_musl_shuf' taskset -c 2 '$BIN' $MUSL_FLAGS \$(cat '$BASE/corpora/musl1336_shuf.list')"
  $RUN probe-hdr-lua "$LOG" bash -c "cd '$SHM/hdr_lua' && PROBE_HDR_DIR='$BASE/out/hdr_lua' taskset -c 2 '$BIN' $LUA_FLAGS \$(cat '$BASE/corpora/lua33.list')"
  $RUN probe-hdr-lua-shuf "$LOG" bash -c "cd '$SHM/hdr_lua_shuf' && PROBE_HDR_DIR='$BASE/out/hdr_lua_shuf' taskset -c 2 '$BIN' $LUA_FLAGS \$(cat '$BASE/corpora/lua33_shuf.list')"
  $RUN probe-hdr-ctest "$LOG" bash -c "cd '$SHM/hdr_ctest' && PROBE_HDR_DIR='$BASE/out/hdr_ctest' taskset -c 2 '$BIN' $CTEST_FLAGS \$(cat '$BASE/corpora/ctest220.list')"

  # Single-unit check (sqlite3.c and Lua lvm.c alone) to verify zero hdr_pool activity on single-unit compiles
  $RUN probe-hdr-single-sqlite "$LOG" bash -c "PROBE_HDR_DIR='$BASE/out/hdr_single_sqlite' taskset -c 2 '$BIN' -w -c -I'$CORP/sqlite' -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION '$CORP/sqlite/sqlite3.c' -o '$SHM/hdr_single/sqlite3.o'"
  $RUN probe-hdr-single-lvm "$LOG" bash -c "PROBE_HDR_DIR='$BASE/out/hdr_single_lvm' taskset -c 2 '$BIN' $LUA_FLAGS '/home/david/buster-fast-bench/census-5254-5282-5289/corpora/lua-5.4.8/src/lvm.c' -o '$SHM/hdr_single/lvm.o'"

  (cd "$SHM/hdr_musl"      && sha256sum -c --quiet "$BASE/out/stock_sha256_musl.txt")
  (cd "$SHM/hdr_musl_shuf" && sha256sum -c --quiet "$BASE/out/stock_sha256_musl.txt")
  (cd "$SHM/hdr_lua"       && sha256sum -c --quiet "$BASE/out/stock_sha256_lua.txt")
  (cd "$SHM/hdr_lua_shuf"  && sha256sum -c --quiet "$BASE/out/stock_sha256_lua.txt")
  (cd "$SHM/hdr_ctest"     && sha256sum -c --quiet "$BASE/out/stock_sha256_ctest.txt")
  echo "PROBE_HDR_SHA256=100%_IDENTICAL"
fi
