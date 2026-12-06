#!/bin/bash
# ship.sh NAME LINK: send a znver5 compiler.link to benchpress as /dev/shm/3743-claude-next/bin/NAME, baked there
# under the 9700X's lock (the cloud container can't bake a znver5 build: it isn't a Zen 5).
set -euo pipefail
name=$1
link=$2
test -f "$link"
D=/dev/shm/3743-claude-next
sha256sum "$link" | cut -c1-16
zstd -q -3 -T4 -c "$link" | tailscale ssh david@benchpress "mkdir -p $D/bin ~/buster-fast-bench/3743-claude-next/logs && cd $D/bin && zstd -dq -c > $name.link && chmod +x $name.link && sha256sum $name.link | cut -c1-16"
tailscale ssh david@benchpress "cd $D/bin && setsid nohup bash -c \"EXCLUSIVE_OWNER=claude-next-3743 EXCLUSIVE_TITLE='tape path: the next architectural improvement (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 120 ./$name.link bake-tables $name.partial --stage-pie; echo bake status \\\$?; if [ -f $name.partial ]; then mv $name.partial $name; else cp $name.link $name; fi; chmod +x $name; ls -la $name; sha256sum $name | cut -c1-16; echo shipped\" > ~/buster-fast-bench/3743-claude-next/logs/ship-$name.log 2>&1 < /dev/null &"
