#!/bin/sh
S=/tmp/claude-1000/s/014072117915/scratchpad
W=/home/david/dev/ai/chatgpt/buster/.claude/worktrees/object-writer-rela-order-4353-f98a26
export CORES_TITLE="#4353 object-writer order tests"
export CORES_LINK="https://github.com/buster14a/buster/issues/4353"
cd "$W" || exit 1
until [ -s "$S/results/lapi-order.txt" ]; do sleep 20; done
cores -n 1 -- ./build/compiler test-object-writer --cross-check > "$S/results/object-writer-cross-check.log" 2>&1
echo "test-object-writer --cross-check exit $?"
cores -n 1 -- ./build/compiler test-debug > "$S/results/debug.log" 2>&1
echo "test-debug exit $?"
cores -n 1 -- ./build/compiler test-foreign --cross-check > "$S/results/foreign.log" 2>&1
echo "test-foreign --cross-check exit $?"
