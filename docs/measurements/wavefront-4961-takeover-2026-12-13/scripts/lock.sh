#!/usr/bin/env bash
# usage: lock.sh TITLE SECONDS COMMAND...
title="$1"; secs="$2"; shift 2
export EXCLUSIVE_OWNER=claude-wf-4961
export EXCLUSIVE_TITLE="$title"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/4961"
exec "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 "$secs" "$@"
