#!/usr/bin/env bash
# usage: lock.sh TITLE SECONDS COMMAND...
title="$1"; secs="$2"; shift 2
export EXCLUSIVE_OWNER=claude-wf-review
export EXCLUSIVE_TITLE="$title"
export EXCLUSIVE_LINK="https://claude.ai/code/session_01TiDLnusgLfvSEBatBWq1p6"
exec "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 "$secs" "$@"
