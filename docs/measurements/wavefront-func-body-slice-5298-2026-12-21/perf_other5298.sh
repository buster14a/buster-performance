#!/usr/bin/env bash
set -euo pipefail
W=$HOME/buster-fast-bench/5298-deepseek
: "${1:?arm}"; arm=$1
: "${2:?corpus}"; c=$2
: "${3:?pad}"; pad=$3
inputs=$W/inputs
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
bin=$W/bin/$arm/buster-wf-cc-p$pad
rad_build=$inputs/raddebugger/build
rad_inc=(-nostdinc -I../src -I../local)
for flag in $(pkg-config --cflags freetype2 2>/dev/null || true); do rad_inc+=("$flag"); done
rad_inc+=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
rad_flags=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 '-D__TIME__="00:00:00"' '-D__DATE__="Jan  1 2026"' "${rad_inc[@]}")
mkdir -p /dev/shm/perf_other5298/$arm/$c
case "$c" in
  radbin)
    cd "$rad_build"
    args=("${rad_flags[@]}" ../src/radbin/radbin_main.c -o "/dev/shm/perf_other5298/${c}_${arm}.o")
    ;;
  lnk)
    cd "$rad_build"
    args=("${rad_flags[@]}" ../src/linker/lnk.c -o "/dev/shm/perf_other5298/${c}_${arm}.o")
    ;;
  lua33)
    lua_files=()
    while IFS= read -r file; do lua_files+=("$file"); done < <(find "$inputs/lua/src" -maxdepth 1 -type f -name '*.c' ! -name 'luac.c' | LC_ALL=C sort)
    lua_flags=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
    cd "/dev/shm/perf_other5298/$arm/$c"
    args=("${lua_flags[@]}" "${lua_files[@]}")
    ;;
  ctest220)
    ct_files=()
    while IFS= read -r file; do ct_files+=("$file"); done < <(find "$inputs/c-testsuite/tests/single-exec" -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
    cd "/dev/shm/perf_other5298/$arm/$c"
    args=(-w -c "${ct_files[@]}")
    ;;
  musl1336)
    musl_files=()
    declare -A musl_seen=()
    for pass in 0 1; do
      while IFS= read -r sub; do
        dir="$sub"
        if [ "$pass" -eq 0 ]; then dir="$sub/x86_64"; fi
        [ -d "$dir" ] || continue
        while IFS= read -r file; do
          base="${file##*/}"
          if [ -z "${musl_seen[$base]:-}" ]; then musl_seen[$base]=1; musl_files+=("$file"); fi
        done < <(find "$dir" -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
      done < <(find "$corpus/libc/musl/src" -mindepth 1 -maxdepth 1 -type d | LC_ALL=C sort)
    done
    musl_flags=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$corpus/libc/musl/arch/x86_64" "-I$corpus/libc/musl/arch/generic" "-I$corpus/musl-generated/obj/src/internal" "-I$corpus/libc/musl/src/include" "-I$corpus/libc/musl/src/internal" "-I$corpus/musl-generated/obj/include" "-I$corpus/libc/musl/include" -c)
    cd "/dev/shm/perf_other5298/$arm/$c"
    args=("${musl_flags[@]}" "${musl_files[@]}")
    ;;
  *) echo unknown; exit 2 ;;
esac
exec timeout -k 5 240 perf stat -x, -r 5 -e instructions:u,branches:u,cycles:u -- taskset -c 2 "$bin" "${args[@]}"
