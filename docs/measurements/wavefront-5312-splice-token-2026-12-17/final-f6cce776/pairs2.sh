#!/bin/bash
D=~/buster-fast-bench/5312-claude/final
B=$D/bin
P=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
export EXCLUSIVE_OWNER=claude-5312 EXCLUSIVE_TITLE="Wavefront #5312: join splices inside tokens" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5360
X=~/buster-fast-bench/exclusive.sh
for pad in 2112 1040 64; do
  echo "== pair sqlite3.c pad $pad (repeat)"
  $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 41 --bytes 9507037 --pair -- base $B/cc-base-p$pad -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o /dev/shm/5312-a.o ::: head $B/cc-head-p$pad -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o /dev/shm/5312-b.o 2>&1 | grep -E "after itself|^pair"
done
rm -f /dev/shm/5312-a.o /dev/shm/5312-b.o
echo "== pairs2 done"
