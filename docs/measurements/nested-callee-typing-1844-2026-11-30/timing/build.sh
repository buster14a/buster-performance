#!/bin/bash
# Builds one tree (main or new) of ~/buster-fast-bench/1844-claude-nested under the 9700X's lock.
cd ~/buster-fast-bench/1844-claude-nested/$1 || exit 1
EXCLUSIVE_OWNER=claude-1844-nested EXCLUSIVE_TITLE="Make nested-call callee typing linear (#1844)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1844 \
    ~/buster-fast-bench/exclusive.sh timeout -k 15 900 env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release
