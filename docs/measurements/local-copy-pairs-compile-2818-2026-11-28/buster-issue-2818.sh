#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-2818 EXCLUSIVE_TITLE="Compare SQLite and 34 Lua compile costs" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2818
lock=$HOME/buster-fast-bench/exclusive.sh
export sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum -c
printf '%s  %s\n' 4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae buster-tier-lua-5.4.8.tar.gz | sha256sum -c
tar xzf buster-tier-lua-5.4.8.tar.gz
mkdir -p receipts output/{base,head}
run_compile() {
    local mode=$1 workload=$2 file
    local flags=(--tier1 --tier1-strict -O2 -march=znver5 -c)
    if [[ $workload == sqlite ]]; then
        "./$mode" "${flags[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" "$sqlite/sqlite3.c" -o "output/$mode/sqlite3.o" || return
    else
        for file in lua-5.4.8/src/*.c; do
            local name=${file##*/}
            "./$mode" "${flags[@]}" -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX "$file" -o "output/$mode/${name%.c}.o" || return
        done
    fi
}
export -f run_compile
for workload in sqlite lua; do
    for round in 0 1 2 3 4 5 6 7 8 9; do
        modes=(base head)
        if ((round % 2)); then modes=(head base); fi
        for mode in "${modes[@]}"; do
            "$lock" timeout 120 taskset -c 2 perf stat -x, -e cycles:u,instructions:u,task-clock -o "receipts/$workload-$round-$mode.perf" bash -c 'run_compile "$@"' _ "$mode" "$workload" > "receipts/$workload-$round-$mode.log" 2>&1
        done
    done
done
size output/base/*.o > receipts/base.size
size output/head/*.o > receipts/head.size
sha256sum output/{base,head}/*.o > receipts/objects.sha256
