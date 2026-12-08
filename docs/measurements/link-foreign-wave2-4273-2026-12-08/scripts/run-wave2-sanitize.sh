#!/bin/bash
set -e
D=$HOME/buster-fast-bench/4273-antigravity
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
mkdir -p $D/tmp $D/results/wave2-sanitize
cd $D/wave2
for sanitizer in address thread; do
  EXCLUSIVE_TITLE="Wave2 $sanitizer sanitizer build" BUSTER_SANITIZER=$sanitizer ~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build.sh --config Release > $D/results/wave2-sanitize/$sanitizer.build.log 2>&1
  echo "build exit $?" >> $D/results/wave2-sanitize/$sanitizer.build.log
  n=0
  for t in "test-link" "test-executable" "test-foreign --cross-check"; do
    n=$((n + 1))
    EXCLUSIVE_TITLE="Wave2 $sanitizer $t" TMPDIR=$D/tmp ~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build/compiler $t > $D/results/wave2-sanitize/$sanitizer.test$n.log 2>&1
    echo "test exit $? ($t)" >> $D/results/wave2-sanitize/$sanitizer.test$n.log
  done
done
rm -rf $D/tmp/buster-*
echo WAVE2_SANITIZE_DONE
