#!/usr/bin/env bash
# usage: lock.sh SECONDS COMMAND...  -- one run under the 9700X lock, with a timeout
secs="$1"; shift
export EXCLUSIVE_OWNER=claude-4961-erff
export EXCLUSIVE_TITLE="Find the parse gap behind musl's unplaced labels"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/4961#issuecomment-7668493159"
exec "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 "$secs" "$@"
