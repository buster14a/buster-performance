#!/usr/bin/env bash
set -euo pipefail
W=$HOME/buster-fast-bench/5298-deepseek
: "${1:?arm}"; arm=$1
: "${2:?pad}"; pad=$2
: "${3:?corpus}"; c=$3
inputs=$W/inputs
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
bin=$W/bin/$arm/buster-wf-cc-p$pad
rad_build=$inputs/raddebugger/build
rad_inc=(-nostdinc -I../src -I../local)
for flag in $(pkg-config --cflags freetype2 2>/dev/null || true); do rad_inc+=("$flag"); done
rad_inc+=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
rad_flags=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "${rad_inc[@]}")
mkdir -p /dev/shm/perf5298
out=/dev/shm/perf5298/${c}_${arm}_p${pad}.o
case "$c" in
  sqlite3) dir=/dev/shm/perf5298; args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$corpus/sqlite" "$corpus/sqlite/sqlite3.c") ;;
  raddbg) dir=$rad_build; args=("${rad_flags[@]}" ../src/raddbg/raddbg_main.c) ;;
  radbin) dir=$rad_build; args=("${rad_flags[@]}" ../src/radbin/radbin_main.c) ;;
  lnk) dir=$rad_build; args=("${rad_flags[@]}" ../src/linker/lnk.c) ;;
  *) echo unknown corpus; exit 2 ;;
esac
cd "$dir"
exec timeout -k 5 200 perf stat -x, -r 15 -e instructions:u,cycles:u,branches:u,branch-misses:u,instructions:k -- taskset -c 2 "$bin" "${args[@]}" -o "$out"
