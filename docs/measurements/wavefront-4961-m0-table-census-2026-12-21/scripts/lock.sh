#!/usr/bin/env bash
# lock.sh COMMAND...: one hold of the 9700X lock for COMMAND.
EXCLUSIVE_OWNER=claude-m0census EXCLUSIVE_TITLE="M0 census: touched bytes and cache fills per engine table (wavefront, buster#4961)" EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLntXnyqxBLRtH8JycyM exec ~/buster-fast-bench/exclusive.sh "$@"
