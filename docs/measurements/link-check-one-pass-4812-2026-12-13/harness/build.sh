#!/bin/sh
# buster#4812: Release builds of main (1ef26815) and the change, both with the same temporary link_check timing
# harness (harness-apply.py), each its own lock hold; then gcc -O2 -S of sqlite3.c as the assembler's input.
export EXCLUSIVE_OWNER=claude-4812 EXCLUSIVE_TITLE="GitHub issue #4812" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4812
D="$HOME/buster-fast-bench/4812-claude"
: > "$D/status"
for t in base fix; do
  cd "$D/$t" || exit 1
  timeout -k 5 900 "$HOME/buster-fast-bench/exclusive.sh" ./build.sh --config Release > "$D/$t.build.log" 2>&1
  echo "$t build exit=$?" >> "$D/status"
done
cd "$D" || exit 1
if [ ! -s "$D/sqlite3-gcc-O2.s" ]; then
  timeout -k 5 300 "$HOME/buster-fast-bench/exclusive.sh" gcc -O2 -S -o "$D/sqlite3-gcc-O2.s" "$HOME/buster-fast-bench/wf-corpus/sqlite/sqlite3.c" > "$D/gcc.log" 2>&1
  echo "gcc exit=$?" >> "$D/status"
fi
echo done >> "$D/status"
