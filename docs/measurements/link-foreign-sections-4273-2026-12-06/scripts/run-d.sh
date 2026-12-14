#!/bin/bash
# The sections step on lanes (stacked on the sections change): main, the sections change and this.
cd ~/buster-fast-bench/4273-opencode
scripts/build-variant.sh d-ecebf8d4e d-ecebf8d4e.patch
D=$PWD
[ -x bin/compiler-d-ecebf8d4e ] || exit 1
python3 scripts/mklists.py ~/buster-fast-bench/linkers-claude/scripts/lists lists/d /dev/shm/4273-opencode --others=bald,wild,mold,lld base=$D/bin/compiler-base c=$D/bin/compiler-c-4062a48f6 d=$D/bin/compiler-d-ecebf8d4e
scripts/queue.sh queue-d.txt "sections step on lanes"
