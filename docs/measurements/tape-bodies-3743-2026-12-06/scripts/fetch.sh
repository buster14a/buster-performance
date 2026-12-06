#!/bin/bash
# fetch.sh TAG: the 9700X's log and traces of run TAG, into bp/logs and bp/traces-TAG (from the cloud session).
set -euo pipefail
tag=$1
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$here/logs" "$here/traces-$tag"
timeout 120 tailscale ssh david@benchpress "cat ~/buster-fast-bench/3743-claude-bodies/logs/$tag.log" > "$here/logs/$tag.log"
timeout 300 tailscale ssh david@benchpress "cd ~/buster-fast-bench/3743-claude-bodies/logs/traces-$tag && tar -cf - . | zstd -q -3 -T4 -c" | zstd -dq -c | tar -xf - -C "$here/traces-$tag"
ls "$here/traces-$tag" | wc -l
