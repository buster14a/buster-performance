#!/bin/bash
# The sections change (no atom for a discarded section, names read once): main against it.
cd ~/buster-fast-bench/4273-opencode
scripts/build-variant.sh c-4062a48f6 final-c.patch
D=$PWD
[ -x bin/compiler-c-4062a48f6 ] || exit 1
python3 scripts/mklists.py ~/buster-fast-bench/linkers-claude/scripts/lists lists/c /dev/shm/4273-opencode --others=bald,wild,mold,lld base=$D/bin/compiler-base c=$D/bin/compiler-c-4062a48f6
scripts/queue.sh queue-c-final.txt "sections step: main against the change"
