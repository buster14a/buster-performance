#!/usr/bin/env bash
# Per-stage counters (buster-wf --perf-stages) of base and head on raddbg and lnk, one lock grant per run.
set -uo pipefail
W=$HOME/buster-fast-bench/5287-claude
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
export PATH=$(dirname "$CLANG"):$PATH
out=$(realpath -m "$1"); mkdir -p "$out"
for arm in base head; do
    "$W/lock.sh" timeout -k 5 600 bash -c "cd $W/$arm && $CLANG -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc tools/wavefront/wf_driver.c -o $W/bin/$arm/buster-wf -lm"
done
cd "$W/inputs/raddebugger/build"
rad_inc=(-nostdinc -I../src -I../local)
for flag in $(pkg-config --cflags freetype2 2>/dev/null || true); do rad_inc+=("$flag"); done
rad_inc+=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
rad_flags=(-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "${rad_inc[@]}")
for u in raddbg/raddbg_main linker/lnk; do
    for arm in base head; do
        n=$(basename $u)
        "$W/lock.sh" timeout -k 5 300 taskset -c 2 "$W/bin/$arm/buster-wf" --perf-stages 5 ../src/$u.c /dev/shm/st5287.o "${rad_flags[@]}" > "$out/$n-$arm.txt" 2>&1
    done
done
rm -f /dev/shm/st5287.o
echo STAGES-DONE
