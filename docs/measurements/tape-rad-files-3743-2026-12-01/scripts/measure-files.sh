#!/usr/bin/env bash
# The file-access change on top of the table entries' tree: k7m against files, at the default placement.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh files; tail -1 build-files.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-files 15 k7=k7m/build/compiler files=files/build/compiler
echo done
} > measure-files.log 2>&1
