#!/bin/bash
# hold.sh PADS... : one hold a pad, one after another
for p in "$@"; do EXCLUSIVE_OWNER=claude-5968-splice EXCLUSIVE_TITLE="Splice hotfix 5968/5969/5970" EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLntmQXRTdvq2nLE7au9 ~/buster-fast-bench/exclusive.sh ~/buster-fast-bench/5968-claude/run.sh $p > ~/buster-fast-bench/5968-claude/pad$p.log 2>&1; done
echo done > ~/buster-fast-bench/5968-claude/sweep.done
