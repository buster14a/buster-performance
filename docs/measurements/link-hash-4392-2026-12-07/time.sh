#!/bin/bash
# 4392-time.sh: the symbol pass's timing, before and after, alternating, each run under the lock.
cd ~/buster-fast-bench/4392-claude || exit 1
export EXCLUSIVE_OWNER=claude-haiku-4392 EXCLUSIVE_TITLE='#4392 link_hash word loads' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4392
run() { ~/buster-fast-bench/exclusive.sh timeout -k 5 900 "$@"; }
printf 'void _start(void) { }\n' > start.c && gcc -c -o objs/start.o start.c
ls objs/*.o | grep -v start > objlist.txt
echo "objs/start.o" >> objlist.txt
for round in 1 2 3 4 5 6; do
    for v in before after; do
        (cd $v && run taskset -c 2 ./build/compiler link-foreign --scalar --lanes 1 --time -static -o ../out-$v $(sed 's|^|../|' ../objlist.txt) > ../time-$v-$round.txt 2>&1; echo "status $?" >> ../time-$v-$round.txt)
    done
done
echo finished > status-time.txt
