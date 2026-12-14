#!/bin/bash
# ship.sh NAME LINK: send a znver5 link built elsewhere (BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh
# --config Release's build/cmake/znver5-g0/Release/compiler.link) to the 9700X as T/bin/NAME, baked there under the
# lock (tape-pipe-3743-2026-12-05's ship.sh).
set -euo pipefail
name=$1 link=$2
zstd -q -3 -T4 -c "$link" | tailscale ssh david@benchpress "cd /dev/shm/3743-claude-small/bin && zstd -dq -c > $name.link && chmod +x $name.link"
tailscale ssh david@benchpress "cd /dev/shm/3743-claude-small/bin && EXCLUSIVE_OWNER=3743-claude-small EXCLUSIVE_TITLE='buster#3743: the tape pipe on small units' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 120 ./$name.link bake-tables $name.partial --stage-pie; echo bake status \$?; if [ -f $name.partial ]; then mv $name.partial $name; else cp $name.link $name; fi; rm -f $name.link; ls -la $name"
