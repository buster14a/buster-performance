#!/usr/bin/env bash
set -euo pipefail
W=$HOME/buster-fast-bench/5298-deepseek
: "${1:?arm}"; arm=$1
: "${2:?corpus}"; c=$2
inputs=$W/inputs
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
bin=$W/bin/$arm/buster-wf
mkdir -p /dev/shm/stages5298
if [ "$c" = sqlite3 ]; then
  exec timeout -k 5 200 taskset -c 2 "$bin" --perf-stages 5 "$corpus/sqlite/sqlite3.c" "/dev/shm/stages5298/sqlite3_$arm.o" -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$corpus/sqlite"
fi
if [ "$c" = raddbg ]; then
  rad_build=$inputs/raddebugger/build
  rad_inc=(-nostdinc -I../src -I../local)
  for flag in $(pkg-config --cflags freetype2 2>/dev/null || true); do rad_inc+=("$flag"); done
  rad_inc+=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
  rad_flags=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "${rad_inc[@]}")
  cd "$rad_build"
  exec timeout -k 5 300 taskset -c 2 "$bin" --perf-stages 5 ../src/raddbg/raddbg_main.c "/dev/shm/stages5298/raddbg_$arm.o" "${rad_flags[@]}"
fi
echo unknown; exit 2
