#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#4388: reproduce #2042's pilot (the exit helper's collapse noise) and look at its mechanism, in one hold.
#   repro.sh OUT
# The executables are the pilot's base placements (base 416ec6ff), copied by reflink into base/.
set -uo pipefail
dir=$HOME/buster-fast-bench/4388-claude
out=$1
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
cc -O2 -o "$dir/reap" "$dir/scripts/reap.c" || exit 1
lua_dir=$dir/inputs/lua-5.4.8/src
lua_arguments() { arguments=(--lanes 1 "${lua_flags[@]}" -c -o "$1/product.o" lstring.c); }
sqlite_arguments() { arguments=(--lanes 1 "${sqlite_flags[@]}" -c -o "$1/product.o" sqlite3.c); }

# 1. The pilot's captures: eight placements, three roles, one copy each in /dev/shm, CPU 2.
for condition in default helper0 default-again; do
    for sentinel in lua sqlite; do
        envs=(BUSTER_REPRO_CONDITION=$condition)
        [[ $condition != helper0 ]] || envs+=(BUSTER_EXIT_HELPER=0)
        shm=$(mktemp -d /dev/shm/buster-4388.XXXXXXXX)
        if [[ $sentinel == lua ]]; then lua_arguments "$shm"; rounds=15; where=$lua_dir; else sqlite_arguments "$shm"; rounds=9; where=$corpus/sqlite; fi
        builds=()
        for role in main head main-again; do for p in "${placements[@]}"; do builds+=(--build "$role" "$dir/base/compiler-$p"); done; done
        echo "before $(vm)" > "$out/$condition-$sentinel.vm"
        (cd "$where" && env "${envs[@]}" timeout -k 5s 60s taskset -c 2 "$collector" time-runs --runs $rounds --warmups 1 --copies 1 --directory "$shm" "${builds[@]}" --list "${arguments[@]}") > "$out/$condition-$sentinel.txt" 2>&1
        echo "after $(vm)" >> "$out/$condition-$sentinel.vm"
        rm -rf -- "$shm"
    done
done
state after-captures >> "$out/state.txt"

# 2. The helper, timed: a fresh copy in /dev/shm, each run's orphans waited for before the next run.
shm=$(mktemp -d /dev/shm/buster-4388.XXXXXXXX)
cp "$dir/base/compiler-0" "$shm/compiler"
lua_arguments "$shm"
(cd "$lua_dir" && timeout -k 5s 60s taskset -c 2 "$dir/reap" --wait 12 -- "$shm/compiler" "${arguments[@]}") > "$out/helper-wait-shm.txt" 2>&1
# The same executable as installed (btrfs), not copied.
(cd "$lua_dir" && timeout -k 5s 60s taskset -c 2 "$dir/reap" --wait 6 -- "$dir/base/compiler-0" "${arguments[@]}") > "$out/helper-wait-btrfs.txt" 2>&1
# Back to back, as time-runs runs them: the orphans' summed CPU time.
(cd "$lua_dir" && timeout -k 5s 60s taskset -c 2 "$dir/reap" --next 30 -- "$shm/compiler" "${arguments[@]}") > "$out/helper-next-shm.txt" 2>&1
(cd "$lua_dir" && BUSTER_EXIT_HELPER=0 timeout -k 5s 60s taskset -c 2 "$dir/reap" --next 30 -- "$shm/compiler" "${arguments[@]}") > "$out/helper0-next-shm.txt" 2>&1
rm -rf -- "$shm"

# 3. What the helper's system calls return, and how long each takes: another fresh copy, traced (times inflated).
shm=$(mktemp -d /dev/shm/buster-4388.XXXXXXXX)
cp "$dir/base/compiler-0" "$shm/compiler"
lua_arguments "$shm"
for trace in 1 2 3; do
    (cd "$lua_dir" && timeout -k 5s 60s taskset -c 2 strace -f -tt -T -e trace=madvise,ioctl,clone3,prctl,rt_sigtimedwait,exit,exit_group,move_pages -o "$out/strace-$trace.txt" "$shm/compiler" "${arguments[@]}") > /dev/null 2>&1
    sleep 0.2
done
rm -rf -- "$shm"
state end >> "$out/state.txt"
echo done > "$out/done"
