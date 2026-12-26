#!/bin/bash
cd ~/buster-fast-bench/jolt-study-claude
export EXCLUSIVE_OWNER=claude-jolt EXCLUSIVE_TITLE="Compare buster with isthisben/jolt" EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLnwWmZ2HQ1WHmasgVp2
for h in ${1:-a b c}; do
  echo "== hold-$h queued $(date -u +%T)"
  ~/buster-fast-bench/exclusive.sh timeout -k 5 118 bash ./hold-$h.sh; echo "== hold-$h status $? $(date -u +%T)"
done
echo ALL DONE
