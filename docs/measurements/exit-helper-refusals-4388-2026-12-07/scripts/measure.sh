#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#4388: one hold's round of the A/B. For each condition, in an order rotated by ROUND, the pilot's captures
# (#2042: eight checker placements, three roles, one copy each in /dev/shm, CPU 2): Lua 5.4.8's lstring.c with
# --tier1 --lanes 1 -c (15 rounds) and SQLite's sqlite3.c with --lanes 1 -c (9 rounds).
#   base           416ec6ff's placements, default environment
#   fix            416ec6ff + the change's placements, default environment; the user's refusals' file is removed
#                  before each capture, so that every capture starts outside a refusal's hold (the fix's worst case)
#   base-helper0   base with BUSTER_EXIT_HELPER=0
#   fix-helper0    fix with BUSTER_EXIT_HELPER=0
#   measure.sh ROUND OUT (absolute)
set -uo pipefail
dir=$HOME/buster-fast-bench/4388-claude
round=$1
out=$2
mkdir -p "$out"
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite_flags=(--target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$corpus/headers/usr/lib/clang/23/include"
    -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include" -DSQLITE_OMIT_LOAD_EXTENSION
    -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$corpus/sqlite"
    --predefines "$corpus/provenance/gnu17-pinned-predefines.txt")
lua_flags=(--tier1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -nostdinc
    -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include"
    -isystem "$corpus/headers/usr/include")
placements=(0 16 32 48 2048 2064 2080 2096)
collector=$dir/trees/base/build/placements/compiler-0
refusals=/dev/shm/buster-huge-pages-refused.$(id -u)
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
conditions=(base fix base-helper0 fix-helper0)
order=()
for i in 0 1 2 3; do order+=("${conditions[(i + round) % 4]}"); done
echo "${order[*]}" > "$out/order.txt"
lua_dir=$dir/inputs/lua-5.4.8/src
for condition in "${order[@]}"; do
    side=${condition%%-*}
    envs=(BUSTER_MEASURE_CONDITION=$condition)
    [[ $condition != *-helper0 ]] || envs+=(BUSTER_EXIT_HELPER=0)
    for sentinel in lua sqlite; do
        shm=$(mktemp -d /dev/shm/buster-4388.XXXXXXXX)
        if [[ $sentinel == lua ]]; then
            arguments=(--lanes 1 "${lua_flags[@]}" -c -o "$shm/product.o" lstring.c); rounds=15; where=$lua_dir
        else
            arguments=(--lanes 1 "${sqlite_flags[@]}" -c -o "$shm/product.o" sqlite3.c); rounds=9; where=$corpus/sqlite
        fi
        builds=()
        for role in main head main-again; do for p in "${placements[@]}"; do builds+=(--build "$role" "$dir/trees/$side/build/placements/compiler-$p"); done; done
        [[ $condition != fix ]] || rm -f -- "$refusals"
        echo "before $(vm)" > "$out/$condition-$sentinel.vm"
        (cd "$where" && env "${envs[@]}" timeout -k 5s 60s taskset -c 2 "$collector" time-runs --runs $rounds --warmups 1 --copies 1 --directory "$shm" "${builds[@]}" --list "${arguments[@]}") > "$out/$condition-$sentinel.txt" 2>&1
        echo "after $(vm)" >> "$out/$condition-$sentinel.vm"
        echo "refusals $(stat -c '%Y %n' "$refusals" 2>/dev/null || echo none) at $(date +%s)" >> "$out/$condition-$sentinel.vm"
        rm -rf -- "$shm"
    done
done
state end >> "$out/state.txt"
echo done > "$out/done"
