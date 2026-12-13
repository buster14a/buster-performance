#!/bin/sh
# #4820: Release builds of main and the change, each its own lock hold; then sqlite3.c's gcc -O2 assembly as input.
export EXCLUSIVE_OWNER=claude-4820 EXCLUSIVE_TITLE="#4820 assembler fixup fields cleared by masked stores" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4820
D="$HOME/buster-fast-bench/4820-claude"
for t in base fix; do
  cd "$D/$t" || exit 1
  timeout -k 5 900 "$HOME/buster-fast-bench/exclusive.sh" ./build.sh --config Release > "$D/$t.build.log" 2>&1
  echo "$t build exit=$?" >> "$D/status"
done
cd "$D" || exit 1
timeout -k 5 300 "$HOME/buster-fast-bench/exclusive.sh" gcc -O2 -S -o "$D/sqlite3-gcc-O2.s" "$HOME/buster-fast-bench/wf-corpus/sqlite/sqlite3.c" > "$D/gcc.log" 2>&1
echo "gcc exit=$?" >> "$D/status"
echo done >> "$D/status"
