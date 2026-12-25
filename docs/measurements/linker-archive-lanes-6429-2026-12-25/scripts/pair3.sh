#!/bin/bash
# Four holds: the eight release links with the 3 MB step (#6429)
cd ~/buster-fast-bench/6363-claude/lanes || exit 1
export EXCLUSIVE_OWNER=claude-6429 EXCLUSIVE_TITLE="Linker: lanes for links from archives (#6429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6429
here=$PWD; suite=$(realpath ../suite); room=/dev/shm/lanes-6429d; mkdir -p $room; : > pair3.txt
for l in clang godot blender pytorch libmergedlo.so; do echo "$l $suite/$l-release @rsp"; done > there/five
echo "firefox $suite/firefox-release @rsp" > there/firefox
pair() { ~/buster-fast-bench/exclusive.sh timeout -k 5 105 ./pair $1 $room/out $here/ld-int-base $here/ld-int-head3 there/$2 >> pair3.txt 2>&1; rm -f $room/out; sleep 20; }
pair 15 five; pair 26 firefox; pair 5 clickhouse; pair 3 tensorflow
rmdir $room; echo finished >> pair3.txt
