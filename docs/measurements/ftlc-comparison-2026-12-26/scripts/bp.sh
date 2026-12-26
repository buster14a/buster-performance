#!/bin/bash
# bp.sh COMMAND: runs COMMAND on benchpress, in the kit's folder, as one hold of the 9700X's lock.
exec timeout "${BP_TIMEOUT:-600}" tailscale ssh david@benchpress "cd ~/buster-fast-bench/ftlc-claude/kit && EXCLUSIVE_OWNER=claude-ftlc EXCLUSIVE_TITLE='FTLC and Buster comparison' EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLnvLMi3jgx5b9YEPGQs ~/buster-fast-bench/exclusive.sh $1"
