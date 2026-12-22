#!/usr/bin/env bash
# start4.sh BASE HEAD: once nothing of the first run is left, checks out both trees and starts queue4.sh.
D="$HOME/buster-fast-bench/5827-claude"; cd "$HOME"
left() { for p in /proc/[0-9]*; do c=$(readlink "$p/cwd" 2>/dev/null) || continue; case "$c" in "$D"|"$D"/*|/dev/shm/5827-claude*) echo "${p#/proc/}";; esac; done; }
while [ -n "$(left)" ]; do sleep 3; done
set -e
git -C "$D/base" fetch -q origin main claude/laughing-sagan-txo7l0; git -C "$D/base" checkout -q "$1"
git -C "$D/head" fetch -q origin main claude/laughing-sagan-txo7l0; git -C "$D/head" checkout -q "$2"
cp "$D"/bin-base/lines.txt "$D/out/lines-base-run1.txt"
echo "base $(git -C "$D/base" rev-parse HEAD) head $(git -C "$D/head" rev-parse HEAD)"
exec "$D/scripts/queue4.sh"
