#!/bin/bash
# #4277's G2 on the 9700X, again for the final head: base (main at ed4b2de1) against final (base plus head-final.patch), each a Release build of its own
# tree here. abrun2 runs each corpus's list with both, in turn, ROUNDS + 1 times (the first a warm-up), pinned to CPU 2,
# one run under the lock per corpus and way: -S on the tape path (the lists as #4255's, tape-s-3817-2026-12-05) and the
# full pipeline's (--no-tape). Each side writes its own texts, on tmpfs (/dev/shm/claude-4277/SIDE/CORPUS-WAY); the texts
# of the last round are then compared between the sides.
B=/home/david/buster-fast-bench/4277-claude
export EXCLUSIVE_OWNER=claude-4277-s07rqu EXCLUSIVE_TITLE="-S per-form table of AT&T spellings (#4277)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4277
X=~/buster-fast-bench/exclusive.sh
M=/dev/shm/claude-4277
unset SOURCE_DATE_EPOCH
until grep -q '^final ' $B/results/build-final.log; do sleep 10; done
base=$B/base/build/compiler
head=$B/final/build/compiler
sha256sum $base $head > $B/results/compilers-final.sha256
for side in base head; do
  for name in sqlite-tape sqlite-full lua-tape lua-full musl-tape; do
    mkdir -p $M/$side/$name
  done
done
for run in sqlite-tape:21 sqlite-full:11 lua-tape:21 lua-full:11 musl-tape:9; do
  name=${run%:*}
  rounds=${run#*:}
  $X taskset -c 2 $B/scripts/abrun2 $rounds $base $B/lists/$name.base $head $B/lists/$name.head > $B/results/g2c-$name.txt 2> $B/results/g2c-$name.err
  echo "g2 $name $?" >> $B/results/g2c.log
done
for name in sqlite-tape sqlite-full lua-tape lua-full musl-tape; do
  texts=$(ls $M/base/$name/*.s | wc -l)
  if diff -r -q $M/base/$name $M/head/$name > /dev/null; then same=identical; else same=DIFFERENT; fi
  echo "$name: $texts texts, $same"
done > $B/results/g2c-identity.txt
du -sb $M/base/* $M/head/* > $B/results/g2c-sizes.txt
# The final head against the baked one (base plus head-bake.patch), which differ in how built bytes reach the text.
baked=$B/baked/build/compiler
for run in sqlite-tape:21 lua-tape:21 musl-tape:9; do
  name=${run%:*}
  rounds=${run#*:}
  $X taskset -c 2 $B/scripts/abrun2 $rounds $baked $B/lists/$name.base $head $B/lists/$name.head > $B/results/g2c-baked-$name.txt 2> $B/results/g2c-baked-$name.err
  echo "g2 baked $name $?" >> $B/results/g2c.log
done
for name in sqlite-tape lua-tape musl-tape; do
  texts=$(ls $M/base/$name/*.s | wc -l)
  if diff -r -q $M/base/$name $M/head/$name > /dev/null; then same=identical; else same=DIFFERENT; fi
  echo "$name, baked against final: $texts texts, $same"
done >> $B/results/g2c-identity.txt
rm -rf $M
echo g2c-done >> $B/results/g2c.log
