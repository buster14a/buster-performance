#!/usr/bin/env bash
# The profiles the record keeps: raddbg_main.c by the fix tree and by the table entries' tree, and the store's
# annotation in each. Each step takes the lock for itself.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./bp-profile.sh scaf/build/compiler prof-fix-merged raddbg/raddbg_main
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./bp-profile.sh k7m/build/compiler prof-k7m raddbg/raddbg_main
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./bp-annotate.sh scaf/build/compiler raddbg/raddbg_main tape_cc_init_store annotate-fix-init-store.txt
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./bp-annotate.sh k7m/build/compiler raddbg/raddbg_main tape_cc_init_store annotate-k7m-init-store.txt
echo done
} > profile-k7m.log 2>&1
