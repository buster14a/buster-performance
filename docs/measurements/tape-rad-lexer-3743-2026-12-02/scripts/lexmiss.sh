#!/usr/bin/env bash
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{ ~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-lexmiss.sh r20g/build/compiler lexmiss raddbg/raddbg_main metagen/metagen_main; echo finished; } > lexmiss.log 2>&1
