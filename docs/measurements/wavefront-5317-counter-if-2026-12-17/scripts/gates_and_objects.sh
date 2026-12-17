#!/bin/bash
# #5331: wf_gates on the branch, and objects of the gated corpora at base vs branch.
set -u
D=$HOME/buster-fast-bench/5331-claude
cd "$D"
[ -d new ] || git clone -q https://github.com/buster14a/buster.git new
[ -d base ] || git clone -q https://github.com/buster14a/buster.git base
(cd new && git fetch -q origin claude/wf-counter-if-5331 && git checkout -q 2158feb207bd1f65a5fe42e58dc49dc1b0d40813)
(cd base && git checkout -q 972214c8)
export EXCLUSIVE_OWNER=claude-5331 EXCLUSIVE_TITLE="Wavefront #5331 __COUNTER__ in #if" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5331
for v in base new; do
  (cd $v && mkdir -p build && clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o build/wf_gates)
done
rm -rf $D/tmp_base $D/tmp_new
C="--ctest $HOME/buster-fast-bench/4961-fable52/corpora/ctest --lua $HOME/buster-fast-bench/4961-fable52/corpora/lua-src --lua-scripts $HOME/buster-fast-bench/4961-fable52/corpora/lua --rad $HOME/buster-fast-bench/4961-fable52/corpora/rad"
(cd new && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build/wf_gates --repo $D/new --tmp $D/tmp_new --keep-tmp $C) > new-gates.log 2>&1; echo "new exit $?" >> status
(cd base && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build/wf_gates --repo $D/base --tmp $D/tmp_base --keep-tmp $C) > base-gates.log 2>&1; echo "base exit $?" >> status
echo done >> status
