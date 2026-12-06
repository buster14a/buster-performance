#!/bin/bash
# shipd.sh NAME LINK: send a znver5 compiler.link to benchpress as /dev/shm/3743-claude-next/bin/NAME, as a zstd patch
# against the base link kept on both sides (ref/main.link; the links differ in the tape unit alone, so a patch is a
# megabyte or two where the link is 88), and bake it there under the 9700X's lock.
set -euo pipefail
name=$1
link=$2
ref=/tmp/claude-0/s/028635369312/scratchpad/next/links/main.link
D=/dev/shm/3743-claude-next
test -f "$link"
sum=$(sha256sum "$link" | cut -c1-16)
zstd -q -19 --long=27 --patch-from="$ref" -c "$link" > /tmp/claude-0/s/028635369312/scratchpad/next/links/$name.patch
ls -la /tmp/claude-0/s/028635369312/scratchpad/next/links/$name.patch | awk '{print "patch bytes", $5}'
tailscale ssh david@benchpress "cd $D/bin && cat > $name.patch && zstd -dq --long=27 --patch-from=$D/ref/main.link $name.patch -o $name.link -f && rm $name.patch && chmod +x $name.link && test \$(sha256sum $name.link | cut -c1-16) = $sum && echo link $sum ok" < /tmp/claude-0/s/028635369312/scratchpad/next/links/$name.patch
tailscale ssh david@benchpress "cd $D/bin && setsid nohup bash -c \"EXCLUSIVE_OWNER=claude-next-3743 EXCLUSIVE_TITLE='tape path: the next architectural improvement (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 120 ./$name.link bake-tables $name.partial --stage-pie; echo bake status \\\$?; if [ -f $name.partial ]; then mv $name.partial $name; else cp $name.link $name; fi; chmod +x $name; rm -f $name.link; ls -la $name; sha256sum $name | cut -c1-16; echo shipped\" > ~/buster-fast-bench/3743-claude-next/logs/ship-$name.log 2>&1 < /dev/null &"
