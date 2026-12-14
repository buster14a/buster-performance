#!/usr/bin/env bash
# Where the cycles are on lc2 (#3952 with lazy lines that pass a block comment and lazy redefinitions): a per-symbol
# cycle profile of RAD's units and Zydis alone, one unit per hold of the lock.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
for unit in metagen/metagen_main raddbg_server/raddbg_server_main linker/lnk raddbg/raddbg_main; do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 600 ./bp-profile.sh lc2/build/compiler prof-lc2 "$unit"
done
echo done
} > profile-lc2.log 2>&1
