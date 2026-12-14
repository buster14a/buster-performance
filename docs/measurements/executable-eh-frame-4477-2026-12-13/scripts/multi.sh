#!/bin/bash
# multi.sh OUT ROUNDS NAME...: builds each tree NAME, then interleaves base and every NAME for ROUNDS rounds.
cd ~/buster-fast-bench/4477-claude
export EXCLUSIVE_OWNER=claude-4477 EXCLUSIVE_TITLE="GitHub issue #4477" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4477
out=$1; rounds=$2; shift 2
for t in "$@"; do (cd $t && timeout 1500 ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > ../build-$t.log 2>&1) && cp $t/build/compiler bin/$t || echo "$t build failed" >> $out.failed; done
scripts/ab.sh $out $rounds base "$@"
echo done > $out/done
