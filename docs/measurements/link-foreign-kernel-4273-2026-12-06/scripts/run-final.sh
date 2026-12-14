#!/bin/bash
cd ~/buster-fast-bench/4273-opencode
while pgrep -u david -f "run-c[3].sh" > /dev/null; do sleep 5; done
scripts/build-variant.sh a-3471048be final-a.patch
scripts/build-variant.sh b-ec209ee0f final-b.patch
scripts/build-variant.sh ab-3471048be-ec209ee0f final-ab.patch
D=$PWD
[ -x bin/compiler-a-3471048be ] && [ -x bin/compiler-b-ec209ee0f ] && [ -x bin/compiler-ab-3471048be-ec209ee0f ] || exit 1
python3 scripts/mklists.py ~/buster-fast-bench/linkers-claude/scripts/lists lists/final /dev/shm/4273-opencode --others=bald,wild,mold,lld base=$D/bin/compiler-base a=$D/bin/compiler-a-3471048be b=$D/bin/compiler-b-ec209ee0f ab=$D/bin/compiler-ab-3471048be-ec209ee0f
scripts/queue.sh queue-final.txt "final timing of the two changes"
