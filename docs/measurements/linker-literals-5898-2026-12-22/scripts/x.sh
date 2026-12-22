#!/usr/bin/env bash
# One line per hold. Usage: x.sh COMMAND...
export EXCLUSIVE_OWNER=claude-5898
export EXCLUSIVE_TITLE="Merge string literals on the lanes (#5898)"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5898
exec ~/buster-fast-bench/exclusive.sh "$@"
