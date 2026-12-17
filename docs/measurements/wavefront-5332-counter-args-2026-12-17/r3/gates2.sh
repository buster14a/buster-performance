#!/bin/bash
# #5332: wf_gates on head and base, keeping objects to compare.
set -u
D=$HOME/buster-fast-bench/5332-claude/r3
cd "$D"
export EXCLUSIVE_OWNER=claude-5332 EXCLUSIVE_TITLE="Wavefront #5332: __COUNTER__ skipped in macro arguments" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5332
for v in base head; do
  (cd $v && mkdir -p build && clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o build/wf_gates)
done
rm -rf $D/tmp_base $D/tmp_head status22
C="--clang /usr/bin/clang --ctest $HOME/buster-fast-bench/4961-fable52/corpora/ctest --lua $HOME/buster-fast-bench/4961-fable52/corpora/lua-src --lua-scripts $HOME/buster-fast-bench/4961-fable52/corpora/lua --rad $HOME/buster-fast-bench/4961-fable52/corpora/rad"
for v in head base; do
  (cd $v && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build/wf_gates --repo $D/$v --tmp $D/tmp_$v --keep-tmp $C) > $v-gates.log 2>&1; echo "$v exit $?" >> status22
done
echo done >> status22
