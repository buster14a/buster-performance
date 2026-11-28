#!/bin/bash
# push-tree.sh NAME: the working tree's diff against the base commit, applied to a clean copy of the base clone on the
# 9700X as tree-NAME (no build).
set -euo pipefail
name=$1
cd /home/user/buster
git diff ${BASE_COMMIT:-a65eb90} -- src > /scratch/bp/$name.patch
timeout 120 tailscale ssh david@benchpress "cd ~/buster-fast-bench/3703-claude-front && rm -rf tree-$name && git clone -q --shared base tree-$name && git -C tree-$name fetch -q ../base refs/remotes/origin/main && git -C tree-$name checkout -q ${BASE_COMMIT:-a65eb90} && git -C tree-$name apply --whitespace=nowarn - && git -C tree-$name diff --stat | tail -1" < /scratch/bp/$name.patch
