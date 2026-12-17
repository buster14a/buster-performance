#!/usr/bin/env bash
# #5328: main's gates for the corpora objects, one lock grant per gate, then compare them with the head's.
set -u
D=/home/david/buster-fast-bench/5328-claude
export EXCLUSIVE_OWNER=claude-5328 EXCLUSIVE_TITLE="Wavefront #5328: wide constant displacements (main's objects)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5333
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
args=(--tmp /dev/shm/5328-claude-base --keep-tmp --ctest $B/ctest/tests/single-exec --lua $B/lua/lua-5.4.8/src --rad /dev/shm/graft-4991/rad/raddebugger-tape-5b0d5f6)
cd $D/base
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o $D/wf_gates_base || exit 1
rm -rf /dev/shm/5328-claude-base
for g in build ctest sqlite lua musl rad; do
    ~/buster-fast-bench/exclusive.sh $D/wf_gates_base "${args[@]}" --only $g
    echo "GATE-EXIT $g $?"
done
cd /dev/shm/5328-claude-gates
n=0; d=0
for o in $(find . -name '*.o' | sort); do
    n=$((n + 1))
    if ! cmp -s "$o" "/dev/shm/5328-claude-base/$o"; then d=$((d + 1)); echo "DIFFERS $o"; fi
done
echo "OBJECTS $d of $n differ"
echo ALL-DONE
