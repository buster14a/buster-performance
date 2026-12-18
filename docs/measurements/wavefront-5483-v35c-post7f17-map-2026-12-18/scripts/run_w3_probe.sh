#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/census-5483-v35c-post7f17-map"
SRC="$WORK/src"
PDIR="$WORK/src_probe"
BIN="$WORK/bin"
RAW="$WORK/raw/w3_probe"
mkdir -p "$PDIR" "$RAW"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"

# Generate disposable probe sources strictly inside $WORK/src_probe (ZERO edits to $SRC!)
python3 "$WORK/scripts/make_probe_7f17.py" "$SRC" "$PDIR" "$WORK/scripts/wf_census_probe.h"

# Build disposable probe binary
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static \
  -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
  -I"$PDIR" -I"$SRC/src" -I"$SRC/tools/wavefront" "$PDIR/wf_cc_probe.c" -o "$BIN/buster-wf-cc-probe"

CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
mapfile -t LUA_FILES < "$WORK/corpora/lua33.list"
mapfile -t MUSL_FILES < "$WORK/corpora/musl1336.list"
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)

OUT="/dev/shm/v35c_probe_$$"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
printf '#include <stdio.h>\nint main(void){printf("hi\\n");return 0;}\n' > "$OUT/hello.c"

hash_dir() {
  (cd "$1" && sha256sum *.o | sort -k2 | sha256sum | awk '{print $1}')
}

printf "corpus\tstock_sha256\tprobe_thp_on_sha256\tprobe_thp_off_sha256\tstatus\n" > "$RAW/parity_sha256.tsv"

run_one() {
  local name="$1"
  local kind="$2"
  shift 2
  local d_st="$OUT/$name/stock"
  local d_on="$OUT/$name/on"
  local d_off="$OUT/$name/off"
  local ok="FAIL" hs="" hon="" hoff=""
  for attempt in 1 2; do
    rm -rf "$d_st" "$d_on" "$d_off"
    mkdir -p "$d_st" "$d_on" "$d_off"
    if [[ "$kind" = "single" ]]; then
      (cd "$d_st"  && taskset -c 2 "$BIN/buster-wf-cc" "$@" -o "$d_st/o.o")
      (cd "$d_on"  && WF_CENSUS_PREFIX="$RAW/${name}.thp_on"  taskset -c 2 "$BIN/buster-wf-cc-probe" "$@" -o "$d_on/o.o")
      (cd "$d_off" && WF_CENSUS_PREFIX="$RAW/${name}.thp_off" taskset -c 2 "$BIN/thpoff" "$BIN/buster-wf-cc-probe" "$@" -o "$d_off/o.o")
    else
      (cd "$d_st"  && taskset -c 2 "$BIN/buster-wf-cc" "$@")
      (cd "$d_on"  && WF_CENSUS_PREFIX="$RAW/${name}.thp_on"  taskset -c 2 "$BIN/buster-wf-cc-probe" "$@")
      (cd "$d_off" && WF_CENSUS_PREFIX="$RAW/${name}.thp_off" taskset -c 2 "$BIN/thpoff" "$BIN/buster-wf-cc-probe" "$@")
    fi
    hs=$(hash_dir "$d_st")
    hon=$(hash_dir "$d_on")
    hoff=$(hash_dir "$d_off")
    if [[ "$hs" = "$hon" && "$hs" = "$hoff" ]]; then
      ok="PASS"
      break
    fi
  done
  printf "%s\t%s\t%s\t%s\t%s\n" "$name" "$hs" "$hon" "$hoff" "$ok" | tee -a "$RAW/parity_sha256.tsv"
  if [[ "$ok" != "PASS" ]]; then
    echo "PARITY FAIL on $name" >&2
    exit 1
  fi
}

run_one sqlite3   single -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c"
run_one shell     single -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c"
run_one raddbg    single "${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c"
run_one radbin    single "${RADF[@]}" "$RAD/src/radbin/radbin_main.c"
run_one lnk       single "${RADF[@]}" "$RAD/src/linker/lnk.c"
run_one lua33     batch  "${LUAF[@]}" "${LUA_FILES[@]}"
run_one musl1336  batch  "${MUSLF[@]}" "${MUSL_FILES[@]}"
run_one stdio_med single -O0 -c "$OUT/hello.c"
echo "W3_PROBE_ALL_PARITY_PASS"
