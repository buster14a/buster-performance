#!/usr/bin/env bash
# One line per hold. Usage: x.sh COMMAND...
export EXCLUSIVE_OWNER=claude-5899
export EXCLUSIVE_TITLE="Linker: merge constants and wide strings (#5899)"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5899
exec ~/buster-fast-bench/exclusive.sh "$@"
