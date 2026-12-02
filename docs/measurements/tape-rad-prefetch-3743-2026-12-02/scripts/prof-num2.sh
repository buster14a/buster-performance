#!/usr/bin/env bash
# Where num2 (round 22's tree) spends its user cycles in RAD's five units: bp-profile.sh under the lock.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{ ~/buster-fast-bench/exclusive.sh timeout -k 5 600 ./bp-profile.sh shifts-num2/compiler-0 prof-num2; echo done; } > prof-num2.log 2>&1
