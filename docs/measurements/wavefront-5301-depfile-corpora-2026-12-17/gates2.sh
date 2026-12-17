#!/usr/bin/env bash
# #5301 PR A head: the full wf_gates, one exclusive.sh grant per gate.
set -u
D=/home/david/buster-fast-bench/5301-claude
K=/home/david/buster-fast-bench/4961-fable52/corpora
CL=$(ls -d $HOME/.cache/buster/benchpress-clang/*/bin/clang | head -1)
export EXCLUSIVE_OWNER=claude-5301 EXCLUSIVE_TITLE="Wavefront #5301: wf_gates on the depfile PR" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5301
X=$HOME/buster-fast-bench/exclusive.sh
T=$D/gates2-tmp
rm -rf $T; mkdir -p $T $D/gates2-logs
cd $D/repo && git fetch -q origin claude/wf-deps-corpora-5301 && git checkout -q FETCH_HEAD && git log --oneline -1
$X timeout -k 5 300 $CL -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o $D/wf_gates2 > $D/gates2-logs/compile.txt 2>&1; echo "COMPILE exit $?"
for g in build self tile ctest sqlite lua musl rad san; do
    $X timeout -k 5 1500 $D/wf_gates2 --only $g --repo $D/repo --tmp $T --keep-tmp --clang $CL --ctest $K/ctest --lua $K/lua-src --lua-scripts $K/lua --rad $K/rad > $D/gates2-logs/$g.txt 2>&1
    echo "GATE $g exit $?"
done
echo ALL-DONE
