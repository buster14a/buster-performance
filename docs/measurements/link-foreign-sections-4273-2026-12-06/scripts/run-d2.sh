#!/bin/bash
# The sections step on lanes (stacked on the sections change): main, the sections change and this.
cd ~/buster-fast-bench/4273-opencode
scripts/build-variant.sh d-dcd456b82 d-dcd456b82.patch
D=$PWD
[ -x bin/compiler-d-dcd456b82 ] || exit 1
python3 scripts/mklists.py ~/buster-fast-bench/linkers-claude/scripts/lists lists/d2 /dev/shm/4273-opencode --others=bald,wild,mold,lld base=$D/bin/compiler-base c=$D/bin/compiler-c-4062a48f6 d=$D/bin/compiler-d-dcd456b82
scripts/queue.sh queue-d2.txt "sections step on lanes"
