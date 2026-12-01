#!/usr/bin/env bash
# Profiles on the lazy tree, once measure-lazy2.sh is done: raddbg_main.c and metagen_main.c whole.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
until tail -1 measure-lazy2.log 2>/dev/null | grep -q '^done'; do sleep 30; done
{
~/buster-fast-bench/exclusive.sh timeout -k 5 400 ./bp-profile.sh lazy2/build/compiler prof-lazy2 raddbg/raddbg_main metagen/metagen_main
echo done
} > profile-lazy2.log 2>&1
