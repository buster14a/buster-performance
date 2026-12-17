#!/usr/bin/env bash
set -euo pipefail

WORK=~/buster-fast-bench/census-5267-5283
CC_STOCK="$WORK/bin/buster-wf-cc"
CC_PROBE="$WORK/bin/buster-wf-cc-census"
THPOFF="$WORK/bin/thpoff"
RAW="$WORK/raw/census"
mkdir -p "$RAW"

OUT=/dev/shm/wf_census_5267_$$
rm -rf "$OUT"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT

CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger
HDR=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers
mapfile -t LUA_FILES < ~/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list
mapfile -t MUSL_FILES < ~/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")

printf '#include <stdio.h>\nint main(void){printf("hi\\n");return 0;}\n' > "$OUT/hello.c"

# Build 1/8th slices (worker 0 slice matching parrun contiguous blocks) for #5283 sizing
LUA_1OF8=("${LUA_FILES[@]:0:5}")
MUSL_1OF8=("${MUSL_FILES[@]:0:167}")

LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)

hash_dir() {
  local d="$1"
  (cd "$d" && sha256sum *.o | sort -k2 | sha256sum | awk '{print $1}')
}

run_one() {
  local name="$1"
  local kind="$2" # single or batch
  shift 2
  local d_stock="$OUT/$name/stock"
  local d_on="$OUT/$name/thp_on"
  local d_off="$OUT/$name/thp_off"
  local match="FAIL"
  local h_stock="" h_on="" h_off=""
  for attempt in 1 2; do
    rm -rf "$d_stock" "$d_on" "$d_off"
    mkdir -p "$d_stock" "$d_on" "$d_off"
    if [ "$kind" = "single" ]; then
      (cd "$d_stock" && taskset -c 2 "$CC_STOCK" "$@" -o "$d_stock/o.o")
      (cd "$d_on"    && WF_CENSUS_PREFIX="$RAW/${name}.thp_on"  taskset -c 2 "$CC_PROBE" "$@" -o "$d_on/o.o")
      (cd "$d_off"   && WF_CENSUS_PREFIX="$RAW/${name}.thp_off" taskset -c 2 "$THPOFF" "$CC_PROBE" "$@" -o "$d_off/o.o")
    else
      (cd "$d_stock" && taskset -c 2 "$CC_STOCK" "$@")
      (cd "$d_on"    && WF_CENSUS_PREFIX="$RAW/${name}.thp_on"  taskset -c 2 "$CC_PROBE" "$@")
      (cd "$d_off"   && WF_CENSUS_PREFIX="$RAW/${name}.thp_off" taskset -c 2 "$THPOFF" "$CC_PROBE" "$@")
    fi
    h_stock=$(hash_dir "$d_stock")
    h_on=$(hash_dir "$d_on")
    h_off=$(hash_dir "$d_off")
    if [ "$h_stock" = "$h_on" ] && [ "$h_stock" = "$h_off" ]; then
      match="PASS"
      break
    fi
  done
  printf "%s\t%s\t%s\t%s\t%s\n" "$name" "$h_stock" "$h_on" "$h_off" "$match" | tee -a "$RAW/parity_sha256.tsv"
  if [ "$match" != "PASS" ]; then
    echo "PARITY MISMATCH on $name!" >&2
    exit 1
  fi
}

printf "corpus\tstock_sha256\tprobe_thp_on_sha256\tprobe_thp_off_sha256\tstatus\n" > "$RAW/parity_sha256.tsv"

run_one sqlite    single -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c"
run_one shell     single -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c"
run_one raddbg    single "${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c"
run_one radbin    single "${RADF[@]}" "$RAD/src/radbin/radbin_main.c"
run_one lnk       single "${RADF[@]}" "$RAD/src/linker/lnk.c"
run_one lua       batch  "${LUAF[@]}" "${LUA_FILES[@]}"
run_one musl      batch  "${MUSLF[@]}" "${MUSL_FILES[@]}"
run_one stdio_med single -O0 -c "$OUT/hello.c"
run_one lua_1of8  batch  "${LUAF[@]}" "${LUA_1OF8[@]}"
run_one musl_1of8 batch  "${MUSLF[@]}" "${MUSL_1OF8[@]}"

echo "ALL 10 CENSUS RUNS + 100% SHA-256 PARITY PASSED!"
