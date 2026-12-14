#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
r=$PWD
export SOURCE_DATE_EPOCH=1792454400 LC_ALL=C
unset CPATH C_INCLUDE_PATH
mode=$1
export EXCLUSIVE_OWNER="codex-$mode" EXCLUSIVE_TITLE="Measure full-driver compile cycles and frozen outputs on SQLite and Lua" EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/$mode"
if [[ $# == 1 ]]; then
 "$HOME/buster-fast-bench/exclusive.sh" timeout 240 taskset -c 2 bash "$r/native-cost.sh" "$mode" locked
 exit 0
fi
out="$r/receipts-$mode"; mkdir -p "$out"
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
lua=$(realpath ../2818/lua-5.4.8/src)
flags=(--tier1 -O2 --lanes=1 -c -w)
if [[ $mode == 2826 ]]; then flags+=(--tier1-passes=+memory); fi
for load in sqlite lua; do
 opts=("${flags[@]}" "-I$lua" "$lua/lvm.c")
 if [[ $load == sqlite ]]; then opts=("${flags[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 "-I$sq" "$sq/sqlite3.c"); fi
 for side in base "$mode"; do
  "./compiler-$side" "${opts[@]}" -o "$out/$load-$side.o" > "$out/$load-$side.log" 2>&1
  "./compiler-$side" --verify "${opts[@]}" -o "$out/$load-$side.cert.o" > "$out/$load-$side.cert.log" 2>&1
  cmp "$out/$load-$side.o" "$out/$load-$side.cert.o"
  sha256sum "$out/$load-$side.o" "$out/$load-$side.cert.o" > "$out/$load-$side.sha256"
 done
 if [[ $mode == 2826 ]]; then cmp "$out/$load-base.o" "$out/$load-$mode.o"; fi
 ../baseline time-runs --runs 10 --warmups 1 --build base "$r/compiler-base" --build head "$r/compiler-$mode" --list "${opts[@]}" -o "$out/current.o" > "$out/$load.timing" 2> "$out/$load.log"
 grep -Fq 'time-runs: done, 0 failed processes' "$out/$load.timing"
 test "$(grep -c '^run .*status 0' "$out/$load.timing")" = 20
done
