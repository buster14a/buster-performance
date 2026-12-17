#!/usr/bin/env bash
# #5332 round 5: rebased head (bf8123ec) vs main 7ea90a90.
set -u
R=$HOME/buster-fast-bench/5332-claude/r5
cd $R
[ -d base ] || git clone -q https://github.com/buster14a/buster.git base
(cd base && git fetch -q origin main && git checkout -q 7ea90a90cdd2a7c4863371db4bd5a9bcba75c55d && git log --oneline -1)
rm -rf head && git clone -q base head && (cd head && git -c user.name=x -c user.email=x@x am -q ../head6.patch && git log --oneline -1) || exit 1
./gates.sh; cat status
cd $R/tmp_head && n=0; d=0; for o in $(find . -name "*.o" | sort); do n=$((n+1)); if ! cmp -s "$o" "../tmp_base/$o"; then d=$((d+1)); echo "DIFFERS $o"; fi; done; echo "OBJECTS $d of $n differ"
cd $R && ./bench.sh
./stages8.sh
echo R5-ALL-DONE
