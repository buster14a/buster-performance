#!/usr/bin/env bash
# tape_cc_refill's annotate (the front's tape_refill and front_resolve inlined in it) with fast9g, in raddbg_main.c and
# metagen_main.c, each its own hold of the lock.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
for unit in raddbg/raddbg_main metagen/metagen_main; do
  name=$(basename $unit)
  ~/buster-fast-bench/exclusive.sh timeout -k 5 600 ./bp-annot.sh fast9g/build/compiler annotrefill-$name ../src/$unit.c tape_cc_refill
done
echo done
} > annot-refill.log 2>&1
