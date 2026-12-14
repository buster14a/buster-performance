#!/bin/bash
# #4429's stacked G2 on the 9700X: stack-base (main at 4f365a0c merged with #4411's d9f6728d) against stack-head
# (stack-base merged with the branch), each a Release build of its own tree here
# (scripts/build.sh). abrun2 (#4277's runner, buster-performance tape-s-forms-4277-2026-12-07) runs each corpus's list
# with both, in turn, ROUNDS + 1 times (the first a warm-up), pinned to CPU 2, one run under the lock per corpus: -S on
# the tape path, the lists #4277's (#4255's) with their paths moved here. Each side writes its own texts on tmpfs
# (/dev/shm/claude-4429/SIDE/CORPUS-WAY); the last round's texts are then compared between the sides. The busiest
# processes and the load go in RESULTS/g2-NAME.before and .after, inside the hold.
B=/home/david/buster-fast-bench/4429-claude
export EXCLUSIVE_OWNER=claude-4429-ym2wzx EXCLUSIVE_TITLE="-S branch targets by one sort and merge (#4429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4429
X=~/buster-fast-bench/exclusive.sh
M=/dev/shm/claude-4429
R=$B/results
unset SOURCE_DATE_EPOCH
until grep -q "^stack-base " $R/build-stack-base.log 2>/dev/null && grep -q "^stack-head " $R/build-stack-head.log 2>/dev/null && grep -q "^profile-done" $R/profile.log 2>/dev/null; do sleep 10; done
base=$B/stack-base/build/compiler
head=$B/stack-head/build/compiler
sha256sum $base $head > $R/compilers-stack.sha256
cc -O2 -o $B/scripts/abrun2 $B/scripts/abrun2.c
for side in base head; do
  for name in sqlite-tape lua-tape musl-tape; do
    mkdir -p $M/$side/$name
  done
done
state='ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg'
for run in sqlite-tape:21 lua-tape:21 musl-tape:9; do
  name=${run%:*}
  rounds=${run#*:}
  $X sh -c "{ $state; } > $R/g2s-$name.before; timeout -k 5 400 taskset -c 2 $B/scripts/abrun2 $rounds $base $B/lists/$name.base $head $B/lists/$name.head > $R/g2s-$name.txt; s=\$?; { $state; } > $R/g2s-$name.after; exit \$s" 2> $R/g2s-$name.err
  echo "g2s $name $?" >> $R/g2s.log
done
for name in sqlite-tape lua-tape musl-tape; do
  texts=$(ls $M/base/$name/*.s | wc -l)
  if diff -r -q $M/base/$name $M/head/$name > /dev/null; then same=identical; else same=DIFFERENT; fi
  echo "$name: $texts texts, $same"
done > $R/g2s-identity.txt
du -sb $M/base/* $M/head/* > $R/g2s-sizes.txt
rm -rf $M
echo g2s-done >> $R/g2s.log
