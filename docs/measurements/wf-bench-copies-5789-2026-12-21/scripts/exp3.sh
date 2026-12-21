#!/usr/bin/env bash
# wf_bench --pair --copies (#5789) on a known A/B: buster#5749's main 6141fb5 against head b724cfc (bin/base, bin/head
# of ~/buster-fast-bench/5669-claude, copied here), sqlite3.c at p0 and p1040 and Lua's 33 units at p0, CPU 2, each
# invocation one lock grant. Each cell runs twice: four fresh copies an arm, and the old way (one file an arm and
# main again on main's file).
set -uo pipefail
W=$HOME/buster-fast-bench/wfcopies-claude
S=/dev/shm/wfcopies-claude
out=$W/exp3
mkdir -p $out $S/sqlite $S/lua
export EXCLUSIVE_OWNER=claude-wfcopies EXCLUSIVE_TITLE="wf_bench --pair copies: file placement bias" EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5789"
L=$HOME/buster-fast-bench/exclusive.sh
WB=$W/bin/wf_bench
c=$W/inputs/sqlite
lua_files=()
while IFS= read -r file; do lua_files+=("$file"); done < <(find "$W/inputs/lua/src" -maxdepth 1 -type f -name '*.c' ! -name 'luac.c' | LC_ALL=C sort)
[ "${#lua_files[@]}" -eq 33 ] || { echo "expected 33 Lua units, got ${#lua_files[@]}" >&2; exit 1; }
sq=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$c" "$c/sqlite3.c" -o "$S/sqlite/sqlite3.o")
lua=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua_files[@]}")
cell() {
    local name=$1 pad=$2 reps=$3 bytes=$4 cwd=$5
    shift 5
    local m=$W/ab/main-p$pad h=$W/ab/head-p$pad
    echo "== $name copies"
    $L timeout -k 5 500 $WB --cpu 2 --reps $reps --repeat 2 --sibling-max 2 --bytes $bytes -C $cwd --copies 4 --copy-dir $S --raw $out/$name-copies.raw --pair -- \
        main $m "$@" ::: head $h "$@" > $out/$name-copies.txt 2> $out/$name-copies.err
    echo "rc=$?"
    echo "== $name one-file"
    $L timeout -k 5 500 $WB --cpu 2 --reps $reps --repeat 2 --sibling-max 2 --bytes $bytes -C $cwd --raw $out/$name-onefile.raw --pair -- \
        main $m "$@" ::: head $h "$@" ::: main-again $m "$@" > $out/$name-onefile.txt 2> $out/$name-onefile.err
    echo "rc=$?"
}
for set in 1 2; do
    cell sqlite3-p0-s$set 0 31 9507037 $S/sqlite "${sq[@]}"
    cell sqlite3-p1040-s$set 1040 31 9507037 $S/sqlite "${sq[@]}"
    cell lua33-p0-s$set 0 21 0 $S/lua "${lua[@]}"
done
echo EXP3-DONE
