#!/usr/bin/env bash
# Large included files mapped instead of read, on top of the file-access tree: files2 against map and map-populate,
# at the default placement. Each step takes the lock for itself.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh map; tail -1 build-map.log
./bp-build.sh mappop; tail -1 build-mappop.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-map 12 files=files2/build/compiler map=map/build/compiler pop=mappop/build/compiler
echo done
} > measure-map.log 2>&1
