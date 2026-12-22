#!/usr/bin/env bash
# One line per hold. Usage: x.sh COMMAND...
export EXCLUSIVE_OWNER=claude-5900
export EXCLUSIVE_TITLE="buster-ld daemon: patch links that merge (#5900)"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5900
exec ~/buster-fast-bench/exclusive.sh "$@"
