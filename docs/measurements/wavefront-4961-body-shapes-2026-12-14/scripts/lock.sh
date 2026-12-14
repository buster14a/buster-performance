#!/usr/bin/env bash
# usage: lock.sh SECONDS COMMAND...
secs="$1"; shift
export EXCLUSIVE_OWNER=claude-4961-memo
export EXCLUSIVE_TITLE="Wavefront-engine single-thread performance (#4961 statement memo)"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/4961#issuecomment-7704758814"
exec "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 "$secs" "$@"
