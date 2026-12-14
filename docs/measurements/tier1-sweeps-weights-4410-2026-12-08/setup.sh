#!/bin/bash
set -euo pipefail
D=~/buster-fast-bench/4410-opencode
C=~/buster-fast-bench/4400-opencode/buster
mkdir -p $D/inputs && cd $D
[ -e buster ] || ln -s $C buster
I=~/buster-fast-bench/3908-codex/inputs
cp -n $I/sqlite/sqlite3.c inputs/ && cp -n $I/st/speedtest1.c inputs/ && cp -n $I/lua/*.lua inputs/ && { [ -d inputs/lua-5.4.8 ] || cp -r $I/lua/lua-5.4.8 inputs/; }
sha256sum inputs/sqlite3.c inputs/speedtest1.c inputs/*.lua inputs/lua-5.4.8/src/lvm.c
cd $C && git fetch -q origin opencode/4410-tier1-sweeps-slice && git checkout -q --detach FETCH_HEAD && git log --oneline -1
EXCLUSIVE_OWNER=opencode-4410 EXCLUSIVE_TITLE="tier1 sweeps step 1 (#4410)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4410 ~/buster-fast-bench/exclusive.sh ./build.sh --config Release 2>&1 | tail -3
echo setup-done
