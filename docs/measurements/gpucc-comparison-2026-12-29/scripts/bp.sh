#!/bin/bash
# bp.sh COMMAND: one hold of the 9700X's lock, in the study's folder.
exec timeout "${BP_TIMEOUT:-900}" tailscale ssh david@benchpress "cd ~/buster-fast-bench/gpucc-study-0901 && EXCLUSIVE_OWNER=claude-gpucc-study EXCLUSIVE_TITLE='gpucc and Buster compared' EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLnuE59xE2BhKJ2znUgQ ~/buster-fast-bench/exclusive.sh $1"
