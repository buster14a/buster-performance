#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#4388: what the exit helper's MADV_COLLAPSE calls return and how long they take, in one hold:
# a default Lua capture as the pilot's (eight placements, three roles, copies in /dev/shm, CPU 2) traced whole,
# then three fresh single copies traced one run each. strace's times are inflated; its results are exact.
#   repro2.sh OUT (absolute)
set -uo pipefail
dir=$HOME/buster-fast-bench/4388-claude
out=$1
mkdir -p "$out"
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
lua_flags=(--tier1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -nostdinc
    -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include"
    -isystem "$corpus/headers/usr/include")
placements=(0 16 32 48 2048 2064 2080 2096)
collector=$dir/base/compiler-0
vm() { grep -E '^(compact_stall|compact_fail|compact_success|pgmigrate_success|thp_collapse_alloc|thp_collapse_alloc_failed|thp_fault_alloc|thp_fault_fallback) ' /proc/vmstat | tr '\n' ' '; echo; }
state()
{
    echo "== $1 $(date -u +%FT%TZ)"
    cat /proc/loadavg
    grep -E 'Normal|DMA32' /proc/buddyinfo
    grep -E '^(MemFree|Cached|Shmem|ShmemHugePages|FileHugePages):' /proc/meminfo | tr -s ' ' | tr '\n' ' '
    echo
    vm
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8
}
cp /var/lib/buster-9700x/owner "$out/lock-owner.txt"
state start > "$out/state.txt"
lua_dir=$dir/inputs/lua-5.4.8/src
shm=$(mktemp -d /dev/shm/buster-4388.XXXXXXXX)
builds=()
for role in main head main-again; do for p in "${placements[@]}"; do builds+=(--build "$role" "$dir/base/compiler-$p"); done; done
echo "before $(vm)" > "$out/traced-lua.vm"
(cd "$lua_dir" && timeout -k 5s 120s taskset -c 2 strace -f -qq -T -tt -e trace=madvise -e signal=none -o "$out/traced-lua.strace" "$collector" time-runs --runs 15 --warmups 1 --copies 1 --directory "$shm" "${builds[@]}" --list --lanes 1 "${lua_flags[@]}" -c -o "$shm/product.o" lstring.c) > "$out/traced-lua.txt" 2>&1
echo "after $(vm)" >> "$out/traced-lua.vm"
rm -rf -- "$shm"
state after-capture >> "$out/state.txt"
for trace in 1 2 3; do
    shm=$(mktemp -d /dev/shm/buster-4388.XXXXXXXX)
    cp "$dir/base/compiler-$((trace * 16))" "$shm/compiler"
    echo "before $(vm)" > "$out/single-$trace.vm"
    (cd "$lua_dir" && timeout -k 5s 60s taskset -c 2 strace -f -qq -T -tt -e trace=madvise,clone3,move_pages,ioctl,exit_group,exit -o "$out/single-$trace.strace" "$shm/compiler" --lanes 1 "${lua_flags[@]}" -c -o "$shm/product.o" lstring.c) > /dev/null 2>&1
    sleep 0.5
    echo "after $(vm)" >> "$out/single-$trace.vm"
    rm -rf -- "$shm"
done
state end >> "$out/state.txt"
echo done > "$out/done"
