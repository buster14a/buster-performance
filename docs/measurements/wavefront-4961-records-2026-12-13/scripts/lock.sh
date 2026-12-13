#!/usr/bin/env bash
# usage: lock.sh TITLE SECONDS COMMAND...  one run under the 9700X lock, with a timeout inside it
title="$1"; secs="$2"; shift 2
export EXCLUSIVE_OWNER=claude-4961-records
export EXCLUSIVE_TITLE="$title"
export EXCLUSIVE_LINK="https://claude.ai/code/session_01TiDLnssW88Fdh6cv3TtEVe"
exec "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 "$secs" "$@"
