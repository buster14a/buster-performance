#!/bin/bash
# try.sh LABEL PATCH [TEST...]: the base tree (main ed4b2de1c) with patches/PATCH applied: a Develop build and each TEST
# (a compiler command, quoted) under the lock, a hold each; then a Release build, copied to bin/compiler-LABEL; then
# the tree put back. Logs in results/try-LABEL.*.
D=$HOME/buster-fast-bench/4273-opencode
export EXCLUSIVE_OWNER=4273-opencode
export EXCLUSIVE_TITLE="buster#4273 debug strings: build and tests of $1"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
label=$1; patch=$2; shift 2
cd $D/base || exit 1
rm -f $D/results/try-$label.done
git checkout -q . && git clean -q -fd src docs
git apply --whitespace=nowarn ../patches/$patch || { echo "patch failed" > $D/results/try-$label.done; exit 1; }
~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build.sh > $D/results/try-$label.develop.log 2>&1
echo "develop build exit $?" >> $D/results/try-$label.develop.log
mkdir -p $D/tmp
n=0
for t in "$@"; do
    n=$((n + 1))
    TMPDIR=$D/tmp ~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build/compiler $t > $D/results/try-$label.test$n.log 2>&1
    echo "test exit $? ($t)" >> $D/results/try-$label.test$n.log
done
~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build.sh --config Release > $D/results/try-$label.release.log 2>&1
status=$?
echo "release build exit $status" >> $D/results/try-$label.release.log
if [ $status = 0 ]; then cp build/compiler $D/bin/compiler-$label.new && mv $D/bin/compiler-$label.new $D/bin/compiler-$label; fi
git checkout -q . && git clean -q -fd src docs
rm -rf $D/tmp/buster-*
echo "finished $status" > $D/results/try-$label.done
