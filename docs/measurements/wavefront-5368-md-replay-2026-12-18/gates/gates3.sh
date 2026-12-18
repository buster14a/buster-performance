#!/usr/bin/env bash
# #5368 head: the full wf_gates, one exclusive.sh grant per gate.
set -u
D=/home/david/buster-fast-bench/5301-claude
CL=$(ls -d $HOME/.cache/buster/benchpress-clang/*/bin/clang | head -1)
export EXCLUSIVE_OWNER=claude-5368 EXCLUSIVE_TITLE="Wavefront #5368: wf_gates on the -MD replay PR" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5368
X=$HOME/buster-fast-bench/exclusive.sh
T=$D/gates3-tmp
rm -rf $T; mkdir -p $T $D/gates3-logs
cd $D/repo && git fetch -q origin claude/wf-dep-replay-5368 && git checkout -q FETCH_HEAD && git log --oneline -1
$X timeout -k 5 300 $CL -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o $D/wf_gates3 > $D/gates3-logs/compile.txt 2>&1; echo "COMPILE exit $?"
for g in build self tile ctest sqlite lua musl rad san; do
    $X timeout -k 5 1500 $D/wf_gates3 --only $g --repo $D/repo --tmp $T --keep-tmp --clang $CL --ctest /home/david/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec --lua /home/david/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src --lua-scripts /home/david/buster-fast-bench/census-5321-5287/corpora/lua_scripts --rad /home/david/buster-fast-bench/census-5254-5282-5289/corpora/rad > $D/gates3-logs/$g.txt 2>&1
    echo "GATE $g exit $? $(grep -h 'GATE \[' $D/gates3-logs/$g.txt | tail -1)"
done
echo ALL-DONE
