#!/usr/bin/env bash
# #5328: wf_gates on the branch head, one lock grant per gate.
set -u
D=/home/david/buster-fast-bench/5328-claude
export EXCLUSIVE_OWNER=claude-5328 EXCLUSIVE_TITLE="Wavefront #5328: wide constant displacements" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5328
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
args=(--tmp /dev/shm/5328-claude-gates --keep-tmp --ctest $B/ctest/tests/single-exec --lua $B/lua/lua-5.4.8/src --rad /dev/shm/graft-4991/rad/raddebugger-tape-5b0d5f6)
cd $D/head
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o $D/wf_gates || exit 1
rm -rf /dev/shm/5328-claude-gates
for g in build self tile ctest sqlite lua musl rad san; do
    ~/buster-fast-bench/exclusive.sh $D/wf_gates "${args[@]}" --only $g
    echo "GATE-EXIT $g $?"
done
echo ALL-DONE
