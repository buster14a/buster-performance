#!/bin/bash
# usage: gates.sh base|new
set -u
d=~/buster-fast-bench/5329-claude
cd $d/$1
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o $d/wf_gates_$1
rm -rf $d/tmp_$1; mkdir -p $d/tmp_$1
start=$(date +%s)
EXCLUSIVE_OWNER=claude-5329 EXCLUSIVE_TITLE="Wavefront #5329: refuse or lay out huge types" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5329 \
  ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 $d/wf_gates_$1 --repo $d/$1 --tmp $d/tmp_$1 --keep-tmp --ctest /home/david/buster-fast-bench/4961-fable52/corpora/ctest --lua /home/david/buster-fast-bench/4961-fable52/corpora/lua-src --lua-scripts /home/david/buster-fast-bench/4961-fable52/corpora/lua --rad /home/david/buster-fast-bench/4961-fable52/corpora/rad > $d/gates_$1.log 2>&1
echo "exit $? seconds $(( $(date +%s) - start ))" >> $d/gates_$1.log
