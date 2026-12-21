#!/bin/bash
cd $HOME/buster-fast-bench/5577-claude || exit 1
for r in 1 2 3; do for arm in main fields off head; do
perf stat -x, -e instructions:u -o /dev/shm/5577-p.txt taskset -c 2 ./z5-$arm -c -w -Iinputs/corpus/sqlite inputs/corpus/sqlite/sqlite3.c -o /dev/shm/5577-x.o > /dev/null 2>&1
echo "sqlite $arm $(grep instructions /dev/shm/5577-p.txt | cut -d, -f1)"
done; done
rm -f /dev/shm/5577-*
