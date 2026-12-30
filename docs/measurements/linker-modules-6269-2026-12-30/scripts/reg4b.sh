#!/bin/bash
# reg4b.sh [SHARDS]: the build's regressions of wt-mod4b's last commit, on the clone $S/reg4b
S=/tmp/claude-0/s/807251852245/scratchpad; M=$S/m4a; R=$S/reg4b; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH
unset BUSTER_TOOLCHAIN BUSTER_HOST_ARCH CLANG
[ -d $R ] || git clone -q --shared /home/user/wt-mod4b $R
cd $R && git fetch -q /home/user/wt-mod4b mod4b && git checkout -q --detach FETCH_HEAD && git status --short | head -3
mkdir -p build $S/regtmp; cc -std=c17 -O2 -Wall -Wextra -Werror -o build/build-regression src/buster/tools/ci/build_regression.c || exit 1
for k in ${1:-3 1 2}; do s=$(date +%s); TMPDIR=$S/regtmp build/build-regression --shard $k/3 > $M/reg-$k.log 2>&1; echo "shard $k: exit $?, $(( $(date +%s) - s )) s, $(grep -c 'build-regression: ok' $M/reg-$k.log) checks"; tail -3 $M/reg-$k.log | cut -c1-600; done
