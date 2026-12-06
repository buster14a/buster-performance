#!/bin/bash
# build-variant.sh LABEL [PATCH]: the base tree with patches/PATCH applied (none: base itself), built Release under the
# lock (one hold, incremental in the one tree), its compiler copied to bin/compiler-LABEL; then the tree put back.
D=$HOME/buster-fast-bench/4273-opencode
export EXCLUSIVE_OWNER=4273-opencode
export EXCLUSIVE_TITLE="buster#4273 linker kernel time: Release build of $1"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
cd $D/base || exit 1
rm -f $D/results/variant-$1.done
git checkout -q . && git status --short | grep -v '^??' > $D/results/variant-$1.status
if [ -n "$2" ]; then git apply --whitespace=nowarn ../patches/$2 || { echo "patch failed" > $D/results/variant-$1.done; exit 1; }; fi
git diff --stat > $D/results/variant-$1.diffstat
~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build.sh --config Release > $D/results/variant-$1.log 2>&1
status=$?
echo "build exit $status" >> $D/results/variant-$1.log
if [ $status = 0 ]; then cp build/compiler $D/bin/compiler-$1.new && mv $D/bin/compiler-$1.new $D/bin/compiler-$1; sha256sum $D/bin/compiler-$1 > $D/results/variant-$1.sha256; fi
git checkout -q .
echo "finished $status" > $D/results/variant-$1.done
