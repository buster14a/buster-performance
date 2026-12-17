#!/bin/bash
# Layout control: base with 192 more pad bytes, so that its hot front end has head's offset in a 4 KiB page.
D=~/buster-fast-bench/5312-claude/final
B=$D/bin
P=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
export EXCLUSIVE_OWNER=claude-5312 EXCLUSIVE_TITLE="Wavefront #5312: join splices inside tokens" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5360
X=~/buster-fast-bench/exclusive.sh
for pair in 64:256 1040:1232 2112:2304; do
  h=${pair%%:*}; b=${pair#*:}
  echo "== pair sqlite3.c base pad $b vs head pad $h"
  $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 41 --bytes 9507037 --pair -- base $D/bin8/cc-base-p$b -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o /dev/shm/5312-a.o ::: head $B/cc-head-p$h -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o /dev/shm/5312-b.o 2>&1 | grep -E "after itself|^pair"
done
rm -f /dev/shm/5312-a.o /dev/shm/5312-b.o
echo "== pairs3 done"
