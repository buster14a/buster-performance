#!/bin/bash
# wf_gates on head (#5326), one 9700X lock hold per gate.
set -u
D=~/buster-fast-bench/5312-claude
K=~/buster-fast-bench/4961-fable52/corpora
export EXCLUSIVE_OWNER=claude-5312 EXCLUSIVE_TITLE="Wavefront #5312: join splices inside tokens" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5360
cd $D/head
~/buster-fast-bench/exclusive.sh timeout -k 5 300 clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o $D/wf_gates || exit 1
for g in self tile ctest sqlite lua musl rad san; do
  echo "== gate $g $(date -u)"
  ~/buster-fast-bench/exclusive.sh timeout -k 5 900 $D/wf_gates --only $g --repo $D/head --tmp /tmp/5312-claude-wfg-$g --ctest $K/ctest --lua $K/lua-src --lua-scripts $K/lua --rad $K/rad > $D/gate-$g.log 2>&1
  echo "rc=$?"
  grep -E "GATE|PASS|FAIL" $D/gate-$g.log | tail -8
  rm -rf /tmp/5312-claude-wfg-$g
done
echo "== done $(date -u)"
