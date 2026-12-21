#!/usr/bin/env bash
# Build radbin with variant compilers $@ (under the lock), check their .rdi output against base's.
set -euo pipefail
W=$HOME/buster-fast-bench/5287-claude
export PATH=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH
R=$W/rt
cd "$W/inputs/raddebugger/build"
rad_inc=(-nostdinc -I../src -I../local)
for flag in $(pkg-config --cflags freetype2 2>/dev/null || true); do rad_inc+=("$flag"); done
rad_inc+=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
rad_flags=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "${rad_inc[@]}")
for arm in "$@"; do
    "$W/bin/$arm/buster-wf-cc-p0" "${rad_flags[@]}" ../src/radbin/radbin_main.c -o "$R/radbin_$arm.o"
    clang -Wl,--start-group "$R/radbin_$arm.o" "$R"/b3_*.o -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o "$R/radbin_$arm"
    (cd /dev/shm/rt5287 && HOME=/dev/shm/rt5287 "$R/radbin_$arm" --rdi "$R/raddbg_c0" --out:/dev/shm/rt5287/$arm.rdi --thread_count:1 > /dev/null)
    cmp /dev/shm/rt5287/base.rdi /dev/shm/rt5287/$arm.rdi && echo "$arm rdi identical to base"
    size "$R/radbin_$arm.o"
done
