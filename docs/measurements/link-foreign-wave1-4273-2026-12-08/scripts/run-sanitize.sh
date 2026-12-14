#!/bin/bash
set -e
D=$HOME/buster-fast-bench/4273-antigravity
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
mkdir -p $D/tmp $D/results/wave1-sanitize
cd $D/wave1
for sanitizer in address thread; do
  EXCLUSIVE_TITLE="Wave1 $sanitizer sanitizer build" BUSTER_SANITIZER=$sanitizer ~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build.sh --config Release > $D/results/wave1-sanitize/$sanitizer.build.log 2>&1
  echo "build exit $?" >> $D/results/wave1-sanitize/$sanitizer.build.log
  n=0
  for t in "test-link" "test-foreign --cross-check"; do
    n=$((n + 1))
    EXCLUSIVE_TITLE="Wave1 $sanitizer $t" TMPDIR=$D/tmp ~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build/compiler $t > $D/results/wave1-sanitize/$sanitizer.test$n.log 2>&1
    echo "test exit $? ($t)" >> $D/results/wave1-sanitize/$sanitizer.test$n.log
  done
done
rm -rf $D/tmp/buster-*
echo SANITIZE_DONE
