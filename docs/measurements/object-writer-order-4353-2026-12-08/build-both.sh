#!/bin/sh
S=/tmp/claude-1000/s/014072117915/scratchpad
W=/home/david/dev/ai/chatgpt/buster/.claude/worktrees/object-writer-rela-order-4353-f98a26
export CORES_TITLE="#4353 object-writer order check"
export CORES_LINK="https://github.com/buster14a/buster/issues/4353"
cd "$S/base" || exit 1
cores -n 2 -- ./build.sh --config Release > "$S/results/base-build.log" 2>&1
echo "base build exit $?"
cd "$W" || exit 1
cores -n 2 -- ./build.sh --config Release > "$S/results/after-build.log" 2>&1
echo "after build exit $?"
