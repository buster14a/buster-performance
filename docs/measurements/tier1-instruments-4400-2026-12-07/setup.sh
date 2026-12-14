#!/bin/bash
set -euo pipefail
D=~/buster-fast-bench/4400-opencode
mkdir -p $D && cd $D
if [ ! -d buster ]; then git clone -q https://github.com/buster14a/buster buster; fi
cd buster && git fetch -q origin opencode/4400-tier1-instruments && git checkout -q --detach FETCH_HEAD && git log --oneline -1
mkdir -p ../inputs && cp -n ~/buster-fast-bench/3130-claude/inputs/sqlite3.c ../inputs/ && [ -d ../inputs/lua-5.4.8 ] || cp -r ~/buster-fast-bench/2042-claude/inputs/lua-5.4.8 ../inputs/
sha256sum ../inputs/sqlite3.c ../inputs/lua-5.4.8/src/lvm.c
EXCLUSIVE_OWNER=opencode-4400 EXCLUSIVE_TITLE="tier1 sweeps step 0 (#4400)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4400 ~/buster-fast-bench/exclusive.sh ./build.sh --config Release 2>&1 | tail -3
echo setup-done
