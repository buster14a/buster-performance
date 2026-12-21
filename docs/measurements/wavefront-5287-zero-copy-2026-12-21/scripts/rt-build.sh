#!/usr/bin/env bash
# Build radbin from wavefront base and head objects (pad 0) and a clang -O0 -g raddbg with DWARF as radbin's input,
# for the generated-program runtime A/B of #5287 (run under the lock). Output in $W/rt.
set -euo pipefail
W=$HOME/buster-fast-bench/5287-claude
export PATH=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH
R=$W/rt
mkdir -p "$R"
rad_tree=$W/inputs/raddebugger
cd "$rad_tree/build"
rad_inc=(-nostdinc -I../src -I../local)
for flag in $(pkg-config --cflags freetype2 2>/dev/null || true); do rad_inc+=("$flag"); done
rad_inc+=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
rad_flags=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "${rad_inc[@]}")
b3=()
for n in sse2 sse41 avx2 avx512; do
    clang -c "$rad_tree/src/third_party/blake3/blake3_${n}_x86-64_unix.S" -o "$R/b3_$n.o"
    b3+=("$R/b3_$n.o")
done
for arm in base head; do
    "$W/bin/$arm/buster-wf-cc-p0" "${rad_flags[@]}" ../src/radbin/radbin_main.c -o "$R/radbin_$arm.o"
    clang -Wl,--start-group "$R/radbin_$arm.o" "${b3[@]}" -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o "$R/radbin_$arm"
done
clang "${rad_flags[@]}" ../src/raddbg/raddbg_main.c -o "$R/raddbg_c0.o"
clang -Wl,--start-group "$R/raddbg_c0.o" "${b3[@]}" -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype -o "$R/raddbg_c0"
mkdir -p /dev/shm/rt5287
for arm in base head; do
    (cd /dev/shm/rt5287 && HOME=/dev/shm/rt5287 "$R/radbin_$arm" --rdi "$R/raddbg_c0" --out:/dev/shm/rt5287/$arm.rdi --thread_count:1 > /dev/null)
done
cmp /dev/shm/rt5287/base.rdi /dev/shm/rt5287/head.rdi && echo "rdi outputs identical"
ls -la "$R" /dev/shm/rt5287
sha256sum "$R"/radbin_base "$R"/radbin_head "$R"/raddbg_c0 /dev/shm/rt5287/*.rdi
