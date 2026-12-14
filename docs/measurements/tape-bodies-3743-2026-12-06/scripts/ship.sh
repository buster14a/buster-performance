#!/bin/bash
# ship.sh NAME TREE: send TREE's linked znver5 compiler to benchpress as bin/NAME (baked there under the lock).
set -euo pipefail
name=$1
tree=$2
link=$tree/build/cmake/znver5-g0/Release/compiler.link
test -f "$link"
D=/dev/shm/3743-claude-bodies
sha256sum "$link" | cut -c1-16
zstd -q -3 -T4 -c "$link" | tailscale ssh david@benchpress "mkdir -p $D/bin && cd $D/bin && zstd -dq -c > $name.link && chmod +x $name.link && sha256sum $name.link | cut -c1-16"
tailscale ssh david@benchpress "cd $D/bin && EXCLUSIVE_OWNER=claude-bodies-3743 EXCLUSIVE_TITLE='tape path: function bodies on more than one thread (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 120 ./$name.link bake-tables $name.partial --stage-pie; echo bake status \$?; if [ -f $name.partial ]; then mv $name.partial $name; else cp $name.link $name; fi; chmod +x $name; rm -f $name.link; ls -la $name; sha256sum $name | cut -c1-16"
