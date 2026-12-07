#!/bin/bash
# sanitize.sh LABEL: the base tree with patches/LABEL.patch, a Release build with each of ThreadSanitizer and
# AddressSanitizer (with UBSan) and the linker's tests under it, a hold each. Logs in results/sanitize-LABEL.*.
D=$HOME/buster-fast-bench/4273-opencode
export EXCLUSIVE_OWNER=4273-opencode
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
label=$1
cd $D/base || exit 1
rm -f $D/results/sanitize-$label.done
git checkout -q . && git clean -q -fd src docs
git apply --whitespace=nowarn ../patches/$label.patch || exit 1
mkdir -p $D/tmp
for sanitizer in thread address; do
    export EXCLUSIVE_TITLE="buster#4273 debug strings: $sanitizer sanitizer"
    BUSTER_SANITIZER=$sanitizer ~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build.sh --config Release > $D/results/sanitize-$label.$sanitizer.build.log 2>&1
    echo "build exit $?" >> $D/results/sanitize-$label.$sanitizer.build.log
    n=0
    for t in "test-foreign --cross-check" test-executable test-dynamic; do
        n=$((n + 1))
        TMPDIR=$D/tmp ~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build/compiler $t > $D/results/sanitize-$label.$sanitizer.test$n.log 2>&1
        echo "test exit $? ($t)" >> $D/results/sanitize-$label.$sanitizer.test$n.log
    done
done
git checkout -q . && git clean -q -fd src docs
rm -rf $D/tmp/buster-*
echo finished > $D/results/sanitize-$label.done
