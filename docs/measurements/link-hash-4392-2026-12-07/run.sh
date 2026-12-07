#!/bin/bash
# 4392-run.sh: build before/after Release, make 4,097 nine-section objects, time link-foreign --scalar --lanes 1 --time.
cd ~/buster-fast-bench/4392-claude || exit 1
export EXCLUSIVE_OWNER=claude-haiku-4392 EXCLUSIVE_TITLE='#4392 link_hash word loads' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4392
run() { ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 "$@"; }
for v in before after; do
    (cd $v && run ./build.sh --config Release > build.log 2>&1; echo "build $v status $?" >> ../status.txt)
done
mkdir -p objs && cd objs || exit 1
run bash -c 'for i in $(seq 0 4096); do
    { for s in 0 1 2 3 4 5 6 7 8; do echo "int d${s}_$i __attribute__((section(\".s$s\"))) = $s;"; done; echo "int sym_$i = $i;"; } > o$i.c
    gcc -O1 -c -o o$i.o o$i.c && rm o$i.c
done'
echo "objs done $(ls *.o | wc -l)" >> ../status.txt
cd .. && ls objs/*.o > objlist.txt
for round in 1 2 3 4 5 6 7 8; do
    for v in before after; do
        (cd $v && run taskset -c 2 ./build/compiler link-foreign --scalar --lanes 1 --time -static -o ../out-$v $(sed 's|^|../|' ../objlist.txt) > ../time-$v-$round.txt 2>&1; echo "status $?" >> ../time-$v-$round.txt)
    done
done
echo finished >> status.txt
