#!/usr/bin/env bash
# One line per hold. Usage: x.sh COMMAND...
export EXCLUSIVE_OWNER=claude-5897
export EXCLUSIVE_TITLE="Linker: pool CIEs in the writer (#5897)"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5897
exec ~/buster-fast-bench/exclusive.sh "$@"
