#!/bin/bash
# PR #5360 head 5e309503 on main e994f006 (rebase over #5354, lower.c only): objects and sqlite3.c pairs at three pads.
set -u
D=~/buster-fast-bench/5312-claude/final6
B=$D/bin
P=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
export EXCLUSIVE_OWNER=claude-5312 EXCLUSIVE_TITLE="Wavefront #5312: join splices inside tokens" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5360
X=~/buster-fast-bench/exclusive.sh
cd $D
chmod +x $B/*
echo "base $(cat bin/BASE.txt) head $(cat bin/HEAD.txt)"
sha256sum $B/buster-wf* $B/cc-*
rm -rf repo && git clone -q https://github.com/buster14a/buster repo && (cd repo && git checkout -q "$(cat ../bin/BASE.txt)" && git -c user.name=agent -c user.email=agent@localhost am -q ../bin/final.patch) || { echo "PATCH DOES NOT APPLY"; exit 1; }
(cd repo && git log --oneline -2)
sed "s#^D=.*#D=$D#; s#O=/tmp/5312-claude-objcmp-final#O=/tmp/5312-claude-objcmp-final6#" ../final/objcmp.sh > objcmp.sh
chmod +x objcmp.sh
$X timeout -k 5 900 ./objcmp.sh > objcmp.log 2>&1
grep "== " objcmp.log | tail -1
for pad in 64 1040 2112; do
  echo "== pair sqlite3.c pad $pad"
  $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 41 --bytes 9507037 --pair -- base $B/cc-base-p$pad -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o /dev/shm/5312-a.o ::: head $B/cc-head-p$pad -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o /dev/shm/5312-b.o 2>&1 | grep -E "after itself|^pair"
done
rm -f /dev/shm/5312-a.o /dev/shm/5312-b.o
echo "== round6 done $(date -u)"
