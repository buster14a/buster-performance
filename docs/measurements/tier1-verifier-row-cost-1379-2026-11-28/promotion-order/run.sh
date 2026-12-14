#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-1379 EXCLUSIVE_TITLE="Check the promotion input with one dominance walk and compare whole SQLite and Lua compiles" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1379 SOURCE_DATE_EPOCH=1792454400
mkdir -p source receipts
tar xzf ../1379-direct-cfg/source.tar.gz -C source
cd source
git apply ../candidate.patch
"$lock" timeout 600 env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release > ../build.log 2>&1
cd ..
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
lua=$(realpath ../1379-constants)/../2818/lua-5.4.8/src
unset CPATH C_INCLUDE_PATH
for load in sqlite lua; do
    common=(-c -w --tier1 --lanes=1)
    if [[ $load == sqlite ]]; then
        common+=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 "-I$sq" "$sq/sqlite3.c")
        digest=012156f751c10bb609d67bf229ba6e76e35d78241dbd6e1b63c829e20bdb4908
    else
        common+=("-I$lua" "$lua/lvm.c")
        digest=fc0c090e5f80bf539a94e9e3d0f0d244261d653b3dfd4932fa83af86c40488d3
    fi
    for side in base head; do
        compiler=../1379-windows/source/build/compiler
        if [[ $side == head ]]; then compiler=source/build/compiler; fi
        "$lock" timeout 120 taskset -c 2 "$compiler" "${common[@]}" -o "receipts/$load-$side.o" > "receipts/$load-$side.log" 2>&1
        printf '%s  %s\n' "$digest" "receipts/$load-$side.o" | sha256sum -c > "receipts/$load-$side.verify"
    done
    "$lock" timeout 100 taskset -c 2 ../baseline time-runs --runs 10 --warmups 1 --build base "$(realpath ../1379-windows/source/build/compiler)" --build head "$(realpath source/build/compiler)" --list "${common[@]}" -o "$root/receipts/current.o" > "receipts/$load.timing" 2> "receipts/$load.log"
    grep -q 'done, 0 failed processes' "receipts/$load.timing"
    test "$(grep -c '^run .*status 0' "receipts/$load.timing")" -eq 20
done
