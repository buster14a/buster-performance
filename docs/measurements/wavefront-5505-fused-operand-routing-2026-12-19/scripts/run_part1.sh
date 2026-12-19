#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/5505-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
BIN="$WORK/bin"
RAW="$WORK/raw/part1"
OUT="$WORK/out"
mkdir -p "$RAW" "$OUT"

# Finish compiling bench_link_kernels
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
  "$WORK/scripts/bench_link_kernels.c" -o "$BIN/bench_link_kernels"
nm -nS "$BIN/bench_link_kernels" | grep -E "run_link" | tee "$RAW/bench_link_kernels_nm.txt"

CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
mapfile -t LUA_FILES < "$WORK/corpora/lua33.list"
mapfile -t MUSL_FILES < "$WORK/corpora/musl1336.list"

RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)

TMP="/dev/shm/c5505_p1_$$"
mkdir -p "$TMP/s_lua" "$TMP/c_lua" "$TMP/s_musl" "$TMP/c_musl"
trap 'rm -rf "$TMP"' EXIT

# 1. Exact 1,374/1,374 .o SHA-256 parity + Part 1 census on all 7 corpora
run_one() {
  local name="$1"
  local sdir="$2"
  local cdir="$3"
  local dump="$4"
  shift 4
  (cd "$sdir" && taskset -c 2 "$BIN/buster-wf-cc" "$@")
  if [ -n "$dump" ]; then
    (cd "$cdir" && WF_C5505_OUT="$RAW/census_${name}.tsv" WF_C5505_DUMP_TOKS="$dump" taskset -c 2 "$BIN/buster-wf-cc-c1" "$@")
  else
    (cd "$cdir" && WF_C5505_OUT="$RAW/census_${name}.tsv" taskset -c 2 "$BIN/buster-wf-cc-c1" "$@")
  fi
}

run_one sqlite3  "$TMP" "$TMP" "$RAW/toks_sqlite3.bin" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "sqlite3.o"
mv "$TMP/sqlite3.o" "$TMP/c_sqlite3.o"
taskset -c 2 "$BIN/buster-wf-cc" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/s_sqlite3.o"

run_one shell    "$TMP" "$TMP" "" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/shell.c" -o "shell.o"
mv "$TMP/shell.o" "$TMP/c_shell.o"
taskset -c 2 "$BIN/buster-wf-cc" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/shell.c" -o "$TMP/s_shell.o"

run_one raddbg   "$TMP" "$TMP" "$RAW/toks_raddbg.bin" "${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "raddbg.o"
mv "$TMP/raddbg.o" "$TMP/c_raddbg.o"
taskset -c 2 "$BIN/buster-wf-cc" "${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/s_raddbg.o"

run_one radbin   "$TMP" "$TMP" "" "${RADF[@]}" "$RAD/src/radbin/radbin_main.c" -o "radbin.o"
mv "$TMP/radbin.o" "$TMP/c_radbin.o"
taskset -c 2 "$BIN/buster-wf-cc" "${RADF[@]}" "$RAD/src/radbin/radbin_main.c" -o "$TMP/s_radbin.o"

run_one lnk      "$TMP" "$TMP" "" "${RADF[@]}" "$RAD/src/linker/lnk.c" -o "lnk.o"
mv "$TMP/lnk.o" "$TMP/c_lnk.o"
taskset -c 2 "$BIN/buster-wf-cc" "${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/s_lnk.o"

run_one lua33    "$TMP/s_lua"  "$TMP/c_lua"  "" "${LUAF[@]}" "${LUA_FILES[@]}"
run_one musl1336 "$TMP/s_musl" "$TMP/c_musl" "" "${MUSLF[@]}" "${MUSL_FILES[@]}"

python3 - "$TMP" <<'PY' | tee "$RAW/parity_1374.txt"
import hashlib, os, sys
tmp = sys.argv[1]
pairs = []
for n in ["sqlite3", "shell", "raddbg", "radbin", "lnk"]:
    pairs.append((n, f"{tmp}/s_{n}.o", f"{tmp}/c_{n}.o"))
for d in ["lua", "musl"]:
    sf = sorted(os.listdir(f"{tmp}/s_{d}"))
    cf = sorted(os.listdir(f"{tmp}/c_{d}"))
    assert sf == cf, f"file list mismatch in {d}"
    for fn in sf:
        pairs.append((f"{d}/{fn}", f"{tmp}/s_{d}/{fn}", f"{tmp}/c_{d}/{fn}"))
ok = 0
bad = 0
for label, a, b in pairs:
    ha = hashlib.sha256(open(a, "rb").read()).hexdigest()
    hb = hashlib.sha256(open(b, "rb").read()).hexdigest()
    if ha == hb: ok += 1
    else:
        bad += 1
        print(f"MISMATCH {label}: {ha} vs {hb}")
print(f"PARITY_RESULT: ok={ok} bad={bad} total={len(pairs)}")
assert bad == 0
PY

# 2. Standalone 9700X microbenchmark of 64-tok ZMM vs 16-tok XMM link kernels under 4-PMC perf stat
for corpus in sqlite3 raddbg; do
  tf="$RAW/toks_${corpus}.bin"
  reps=200
  [ "$corpus" = "raddbg" ] && reps=60
  for mode in 64f 64b 16f 16b; do
    taskset -c 2 perf stat -j -r 5 -e cycles:u,instructions:u,branch-misses:u,r1000001a0:u \
      -o "$RAW/kbench_${corpus}_${mode}.json" -- "$BIN/bench_link_kernels" "$tf" "$mode" "$reps" \
      > "$RAW/kbench_${corpus}_${mode}.txt"
  done
done

echo "RUN_PART1_OK"
