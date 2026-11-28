#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
export EXCLUSIVE_OWNER=codex-2826 EXCLUSIVE_TITLE="Measure same-block store-to-load forwarding on SQLite and all five Lua scripts" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
lock=$HOME/buster-fast-bench/exclusive.sh
mkdir -p source work
tar xzf ../1379-direct-cfg/source.tar.gz -C source
cd source
git apply ../local-stores.patch
"$lock" timeout 600 env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release > ../build.log 2>&1
cd ..
clang=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
"$lock" timeout 450 taskset -c 2 "$root/source/build/compiler" measure-tier1-programs --clang "$clang" --sqlite "$sqlite" --speedtest "$root/../2826" --lua "$root/../2818/lua-5.4.8/src" --scripts "$root/../2826/scripts" --runs 5 --compiles 3 --directory "$root/work" --keep --variant --tier1-passes=+memory > results.txt 2> results.log
tail -3 results.txt
