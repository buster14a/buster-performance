#!/bin/bash
# pair.sh NAME BASE HEAD: wf_bench --pair of two static drivers on a cold sqlite3.c compile (a process a compile, CPU
# 2), inside one hold of the lock. NAME labels the output; BASE and HEAD are files in bin/.
set -u
cd "$(dirname "$0")"
. ./common.sh
name=${1:?a name}; base=${2:?base}; head=${3:?head}
out=results/pair
mkdir -p "$out" "$SHM"
hold_notes "$out" "before $name"
head/build/wf_bench --reps 31 --bytes "$SQLITE_BYTES" --raw "$out/$name.raw" --pair -- base "$BIN/$base" -O0 -c "${SQLITE_OPTIONS[@]}" "$sqlite/sqlite3.c" -o "$SHM/pair.a.o" ::: head "$BIN/$head" -O0 -c "${SQLITE_OPTIONS[@]}" "$sqlite/sqlite3.c" -o "$SHM/pair.b.o" > "$out/$name.txt" 2>&1
status=$?
sha256sum "$SHM/pair.a.o" "$SHM/pair.b.o" >> "$out/$name.txt"
hold_notes "$out" "after $name"
exit $status
