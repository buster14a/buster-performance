#!/usr/bin/env bash
set -euo pipefail
W=$HOME/buster-fast-bench/5298-deepseek
: "${1:?corpus}"; c=$1
: "${2:?pad}"; pad=$2
: "${3:?reps}"; reps=$3
inputs=$W/inputs
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
rad_build=$inputs/raddebugger/build
rad_inc=(-nostdinc -I../src -I../local)
for flag in $(pkg-config --cflags freetype2 2>/dev/null || true); do rad_inc+=("$flag"); done
rad_inc+=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
rad_flags=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "${rad_inc[@]}")
mkdir -p /dev/shm/wf_copies_5298 /dev/shm/wf_out_5298
raw="$W/results4/final_pair_${c}_p${pad}.raw"
common=(--cpu 2 --reps "$reps" --repeat 2 --sibling-max 2 --copies 4 --copy-dir /dev/shm/wf_copies_5298 --raw "$raw" --pair --)
case "$c" in
  sqlite3)
    args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$corpus/sqlite" "$corpus/sqlite/sqlite3.c")
    cd /dev/shm/wf_out_5298
    exec "$W/bin/wf_bench" "${common[@]}" base "$W/bin/base/buster-wf-cc-p${pad}" "${args[@]}" -o /dev/shm/wf_out_5298/base_sq.o ::: head "$W/bin/head/buster-wf-cc-p${pad}" "${args[@]}" -o /dev/shm/wf_out_5298/head_sq.o
    ;;
  raddbg)
    args=("${rad_flags[@]}" ../src/raddbg/raddbg_main.c)
    exec "$W/bin/wf_bench" -C "$rad_build" "${common[@]}" base "$W/bin/base/buster-wf-cc-p${pad}" "${args[@]}" -o /dev/shm/wf_out_5298/base_rad.o ::: head "$W/bin/head/buster-wf-cc-p${pad}" "${args[@]}" -o /dev/shm/wf_out_5298/head_rad.o
    ;;
  *) echo unknown; exit 2 ;;
esac
