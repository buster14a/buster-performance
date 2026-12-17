#!/bin/bash
# main (bbaa943b) vs head (#5326) on sqlite3.c and shell.c, 9700X, one lock hold.
set -u
D=~/buster-fast-bench/5326-claude
B=$D/bin
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
O=/tmp/5326-claude-perf
mkdir -p $O
echo "== $(date -u) $(uname -n)"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
sha256sum $B/buster-wf-cc-base $B/buster-wf-cc-head $B/buster-wf-base $B/buster-wf-head $B/cc-*
for f in sqlite3.c shell.c; do
  for v in base head; do taskset -c 2 $B/buster-wf-cc-$v -c -w -I$C $C/$f -o $O/$f-$v.o; done
  cmp $O/$f-base.o $O/$f-head.o && echo "$f: objects identical"
done
for v in base head base head; do
  echo "== perf-stages $v"
  taskset -c 2 $B/buster-wf-$v --perf-stages 5 $C/sqlite3.c $O/ps-$v.o -w -I$C 2>&1 | grep -vE "^ +[a-z_]+=|^$" | head -60
done
for pad in 64 1040 2112; do
  echo "== pair sqlite3.c pad $pad"
  $B/wf_bench --cpu 2 --reps 31 --bytes 9507037 --pair -- base $B/cc-base-p$pad -c -w -I$C $C/sqlite3.c -o $O/a.o ::: head $B/cc-head-p$pad -c -w -I$C $C/sqlite3.c -o $O/b.o 2>&1 | grep -v "^sample"
done
cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
rm -rf $O
echo "== done $(date -u)"
