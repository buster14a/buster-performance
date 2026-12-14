#!/bin/bash
# ship.sh NAME [TREE]: send the tree's linked znver5 compiler to benchpress as bin/NAME (baked there under the lock).
set -euo pipefail
name=$1
tree=${2:-/home/user/buster}
link=$tree/build/cmake/znver5-g0/Release/compiler.link
test -f "$link"
zstd -q -3 -T4 -c "$link" | tailscale ssh david@benchpress "mkdir -p /dev/shm/3743-claude-fable/bin && cd /dev/shm/3743-claude-fable/bin && zstd -dq -c > $name.link && chmod +x $name.link && ls -la $name.link"
tailscale ssh david@benchpress "cd /dev/shm/3743-claude-fable/bin && EXCLUSIVE_OWNER=claude-fable-3743 EXCLUSIVE_TITLE='tape path single-core throughput redesign' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 120 ./$name.link bake-tables $name.partial --stage-pie; echo bake status \$?; if [ -f $name.partial ]; then mv $name.partial $name; else cp $name.link $name; fi; rm -f $name.link; ls -la $name; df -h ~ /dev/shm | tail -2"
