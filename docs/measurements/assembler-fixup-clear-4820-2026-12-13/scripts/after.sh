#!/bin/sh
# #4820, after build.sh: each tree's test-assembler --cross-check (binutils 2.47) as its own lock hold, then measure.sh as one.
export EXCLUSIVE_OWNER=claude-4820 EXCLUSIVE_TITLE="#4820 assembler fixup fields cleared by masked stores" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4820
D="$HOME/buster-fast-bench/4820-claude"
until grep -q done "$D/status"; do sleep 10; done
for t in base fix; do
  cd "$D/$t" || exit 1
  timeout -k 5 600 "$HOME/buster-fast-bench/exclusive.sh" ./build/compiler test-assembler --cross-check > "$D/$t.cross-check.log" 2>&1
  echo "$t cross-check exit=$?" >> "$D/status"
done
cd "$D" || exit 1
timeout -k 5 600 "$HOME/buster-fast-bench/exclusive.sh" "$D/measure.sh" > "$D/measure.log" 2>&1
echo "measure exit=$?" >> "$D/status"
echo all-done >> "$D/status"
