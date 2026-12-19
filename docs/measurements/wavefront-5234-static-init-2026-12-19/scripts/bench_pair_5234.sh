#!/usr/bin/env bash
set -euo pipefail
A="$1"; B="$2"; OUT="$3"; CORP_NAME="$4"; PAIRS="${5:-25}"
W=~/buster-fast-bench/5234-agy
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD=~/buster-fast-bench/census-5484-v4a-zmm-locals/corpora/rad/raddebugger
HDR=~/buster-fast-bench/census-5484-v4a-zmm-locals/corpora/rad/headers
LUA_DIR=/home/david/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src
mkdir -p "$OUT"
TDIR=$(mktemp -d /tmp/wf5234-bp-XXXXXX)
trap 'rm -rf "$TDIR"' EXIT

RAD_INC=(-nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system" -DBUILD_CLI=1 -DBUILD_CONSOLE_INTERFACE=1 -D_GNU_SOURCE)
MUSL_ARGS=(-I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -D_XOPEN_SOURCE=700)

ARGS=()
case "$CORP_NAME" in
  sqlite3)  ARGS=(-c "$CORP/sqlite/sqlite3.c" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -o "$TDIR/out.o") ;;
  shell)    ARGS=(-c "$CORP/sqlite/shell.c" -I"$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -o "$TDIR/out.o") ;;
  raddbg)   ARGS=(-c "$RAD/src/raddbg/raddbg_main.c" "${RAD_INC[@]}" -o "$TDIR/out.o") ;;
  radbin)   ARGS=(-c "$RAD/src/radbin/radbin_main.c" "${RAD_INC[@]}" -o "$TDIR/out.o") ;;
  lnk)      ARGS=(-c "$RAD/src/linker/lnk.c" "${RAD_INC[@]}" -o "$TDIR/out.o") ;;
  lua33)    mapfile -t LFILES < ~/buster-fast-bench/census-5484-v4a-zmm-locals/corpora/lua33.list
            ARGS=(-c -DLUA_USE_LINUX -I"$LUA_DIR" "${LFILES[@]}") ;;
  musl1336) mapfile -t MFILES < ~/buster-fast-bench/census-5484-v4a-zmm-locals/corpora/musl1336.list
            ARGS=(-c "${MUSL_ARGS[@]}" "${MFILES[@]}") ;;
  *) echo "Unknown corpus $CORP_NAME"; exit 2 ;;
esac

echo "=== $CORP_NAME ($A vs $B, pairs=$PAIRS) ==="
{
  echo "pre_loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
} > "$OUT/${CORP_NAME}_load.txt"

cd "$TDIR"
for P in 0 1040 2096; do
  "$W/bin/wf_bench" --cpu 2 --reps "$PAIRS" --repeat 2 --raw "$OUT/${CORP_NAME}_p${P}.tsv" \
    --pair -- "$A" "$W/bin/buster-wf-cc-${A}-p${P}" "${ARGS[@]}" \
    ::: "$B" "$W/bin/buster-wf-cc-${B}-p${P}" "${ARGS[@]}" | tee "$OUT/${CORP_NAME}_p${P}.txt" | grep -E "SUMMARY|ratio|other|self|median" || true
done

for ARM in "$A" "$B"; do
  taskset -c 2 perf stat -j -r 5 -e cycles:u,cycles:k,instructions:u,branch-misses:u \
    -o "$OUT/${CORP_NAME}_perfA_${ARM}.json" \
    "$W/bin/buster-wf-cc-${ARM}-p0" "${ARGS[@]}" >/dev/null
  taskset -c 2 perf stat -j -r 5 -e L1-dcache-load-misses:u,L1-icache-load-misses:u,op_cache_hit_miss.op_cache_miss:u \
    -o "$OUT/${CORP_NAME}_perfB_${ARM}.json" \
    "$W/bin/buster-wf-cc-${ARM}-p0" "${ARGS[@]}" >/dev/null
done
python3 "$W/print_pmc_5234.py" "$OUT" "$CORP_NAME" "$A" "$B"

{
  echo "post_loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
} >> "$OUT/${CORP_NAME}_load.txt"
